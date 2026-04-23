#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iosfwd>
#include <parser/bencodeparse.hpp>
#include <string>

using namespace std;
using namespace TorrentClient;

struct streamState {
  ifstream &stream;
  streampos initialPos;
  ios_base::iostate initialFlag;
  bool canceled{false};

  streamState(ifstream &_input)
      : stream(_input), initialPos(_input.tellg()),
        initialFlag(_input.rdstate()) {}
  ~streamState() {
    if (canceled)
      return;
    stream.clear();
    stream.seekg(initialPos);
    stream.setstate(initialFlag);
  }
  inline void switch_state() noexcept { canceled = (canceled) ? false : true; }
};

iparser::iparser(std::unique_ptr<DataReader> reader) noexcept
    : input(std::move(reader)) {}
iparser::iparser(iparser &&param) noexcept : input(std::move(param.input)) {}

/// @brief constructs iparser and with opened file
/// THROWS EXCEPTIONS
/// @param filePath path to file
iparser::~iparser() { input.~unique_ptr(); }
void iparser::runFileChecks() const {
  if (!input->is_open())
    throw std::runtime_error(input->UsedFilePath().u8string() +
                             " file is not open");

  string extension = input->UsedFilePath().extension().string();
  std::transform(extension.begin(), extension.end(), extension.begin(),
                 ::tolower);
  if (extension != ".torrent") {
    throw std::runtime_error(
        (input->UsedFilePath().u8string() + " not a .torrent file"));
  }

  if (std::filesystem::file_size(input->UsedFilePath()) > (512 * 1024))
    throw std::runtime_error(input->UsedFilePath().string() + " file too big");

  auto firstChar = input->operator[](0);
  std::string errorMsg = "Invalid torrent file: expected 'd', got '";
  if (!firstChar.has_value())
    errorMsg += "EOF";
  else if (firstChar.value() != 'd') {
    errorMsg += static_cast<char>(firstChar.value());
    errorMsg += "'";
    throw std::runtime_error(errorMsg);
  }
}

constexpr int iparser::get_chunkSize() const { return chunkSize; }

std::optional<streampos>
iparser::getPropertyPosition(const string_view &param) {
  if (param.empty())

    return nullopt;
  if (param.size() > chunkSize)
    throw runtime_error(string("search parameter cant be longer than ") +
                        to_string(chunkSize));
  if (!input->is_open())
    throw runtime_error("getPropertyPosition error, " +
                            input->UsedFilePath().string() += " is not open");

  unsigned int totalStringSize = param.size() + chunkSize;
  size_t currentPos = 0;

  auto read = [&currentPos,
               this]() -> std::optional<std::vector<unsigned char>> {
    auto block = input->get_block(currentPos, chunkSize);
    // currentPos += (block.has_value()) ? block.value().size() : 0;
    if (block.has_value()) {
      currentPos += block.value().size();
    }
    return block;
  };

  std::optional<std::vector<unsigned char>> chunk{std::vector<unsigned char>{}};
  chunk.value().resize(totalStringSize, '0');
  vector<unsigned char> overlapBuffer{};
  overlapBuffer.reserve(param.size());

  std::vector<unsigned char>::iterator begin{chunk.value().begin()};
  std::vector<unsigned char>::iterator end{chunk.value().end()};
  std::vector<unsigned char>::iterator posIter{};

  // data that you get when reading a chunkSize of bytes from file
  std::optional<std::vector<unsigned char>> data{};

  auto calculateResult = [&]() -> optional<streampos> {
    optional<streampos> result{0};
    result = currentPos -
             ((data.value().size() + param.size()) - distance(begin, posIter));
    return result;
  };

  data = read();
  while (input->is_good()) {
    if (!data.has_value()) {
      return nullopt;
    }

    unsigned int data_size = data.value().size();
    copy(
        data.value().begin(),
        (data.value().begin() + static_cast<unsigned int>(data.value().size())),
        (begin + static_cast<unsigned int>(param.size())));

    posIter = std::search(begin, end, param.begin(), param.end());
    if (posIter != end) {
      return calculateResult();
    }

    copy(end - param.size(), end, overlapBuffer.begin());
    copy(overlapBuffer.begin(), overlapBuffer.begin() + param.size(),
         chunk.value().begin());

    data = read();
  }
  if (data.value().size() > 0) {

    begin = chunk.value().begin();
    end = begin + static_cast<unsigned int>(param.size()) +
          static_cast<unsigned int>(data.value().size());

    copy(
        data.value().begin(),
        (data.value().begin() + static_cast<unsigned int>(data.value().size())),
        (begin + static_cast<unsigned int>(param.size())));
    copy(overlapBuffer.begin(),
         overlapBuffer.begin() + static_cast<unsigned int>(param.size()),
         chunk.value().begin());

    posIter = std::search(begin, end, param.begin(), param.end());
    if (posIter != end) {
      return calculateResult();
    }
  }
  return nullopt;
}
std::optional<std::pair<std::string, bencodeElem>>
TorrentClient::get_bencode_pair(std::string_view bencode_line) noexcept {
  auto first = deserialize_simple(bencode_line);
  if (!first.has_value() ||
      first.value().getStoredTypeAsKey() != bencodeKeySymbols::stringstart) {
    return nullopt;
  }
  auto length_of_first{first->calculateStringSize()};
  if (length_of_first > bencode_line.length()) {
    return nullopt;
  }
  auto second{deserialize(bencode_line.substr(length_of_first))};
  if (!second.has_value())
    return nullopt;

  return make_pair(std::get<string>(*first.value().data), second.value());
}

std::shared_ptr<torrentFile> iparser::get_torrent(TorrentFiletype file_type) {
  switch (file_type) {
  case TorrentClient::TorrentFiletype::empty: {

    break;
  }
  case TorrentClient::TorrentFiletype::simple: {
    if (!input->is_open() || input->is_good()) {
      return nullptr;
    }
    try {
      runFileChecks();
    } catch (exception ex) {
      return nullptr;
    }
    // TODO:Finish this
    break;
  }
  case TorrentClient::TorrentFiletype::lazy: {

    break;
  }
  }
  return nullptr;
}

std::shared_ptr<torrentFile>
iparser::get_torrent(std::filesystem::path file_path,
                     TorrentFiletype file_type) {
  input->open_file(file_path);
  return get_torrent(file_type);
}

optional<bencodeElem>
TorrentClient::deserialize_simple(const std::string_view &param) {
  if (param.length() < 2)
    return nullopt;
  size_t current_indent = 1;
  switch (getKeyFromChar(param[0])) {
  case bencodeKeySymbols::stringstart: {
    size_t delimeter_pos = param.find(':');
    if (delimeter_pos == string::npos) {
      return nullopt;
    }
    auto length_of_param_string{getStringPropLength(param, delimeter_pos)};
    if (!length_of_param_string.has_value() ||
        *length_of_param_string + 2 > param.length()) {
      return nullopt;
    }
    string buffer{
        param.substr(delimeter_pos + 1, length_of_param_string.value())};
    auto countDigits = [](size_t number) -> size_t {
      if (number == 0)
        return 1;
      return floor(log10(number)) + 1;
    };
    return make_optional<bencodeElem>(bencodeElem{buffer});
  }
  case bencodeKeySymbols::intstart: {
    if (param[0] != 'i')
      throw runtime_error("bencode deserialization error, wrong int format");
    if (param[1] == '0')
      throw runtime_error("bencode deserialization error, invalid int format");
    size_t end_pos{param.find("e")};
    if (end_pos == string::npos)
      return nullopt;
    optional<int> result{};
    try {
      result = stoi(string{param.substr(1, end_pos - 1)}); // i _ _ _ e

    } catch (exception ex) {
      return nullopt;
    }

    return bencodeElem{result.value()};
  }
  case bencodeKeySymbols::liststart: {
    return nullopt;
    break;
  }
  case bencodeKeySymbols::mapstart: {
    return nullopt;
    break;
  }
  default:
    return bencodeElem{};
  }
}
std::optional<bencodeElem>
TorrentClient::deserialize(const std::string_view &param) {
  if (param.length() < 2)
    return nullopt;
  switch (getKeyFromChar(param[0])) {
  case bencodeKeySymbols::stringstart: {
    return deserialize_simple(param);
  }
  case bencodeKeySymbols::intstart: {
    return deserialize_simple(param);
  }
  case bencodeKeySymbols::liststart: {
    size_t current_indent = 1;
    if (param[0] != 'l')
      throw runtime_error("bencode deserialization error, wrong list format");
    optional<bencodeElem> result(bencodeList{});
    auto &ref = get<bencodeList>(*result.value().data); // shortcut
    optional<bencodeElem> temp;

    while (param[current_indent] != 'e' && current_indent <= param.length()) {
      temp = deserialize(param.substr(current_indent));
      if (!temp.has_value()) {
        return nullopt;
      }

      ref.push_back(temp.value());
      current_indent += ref.back().calculateStringSize();
    };
    return result;
  }

  case bencodeKeySymbols::mapstart: {
    size_t current_indent = 1;
    bencodeElem result(bencodeDict{});
    auto &ref = get<bencodeDict>(*result.data);
    string key{""};

    do {
      if ((getKeyFromChar(param[current_indent]) == bencodeKeySymbols::end)) {
        return bencodeElem{bencodeDict{}};
      }
      if (getKeyFromChar(param[current_indent]) !=
          bencodeKeySymbols::stringstart) {
        return nullopt;
      }
      optional<bencodeElem> &&key_elem =
          deserialize(param.substr(current_indent));
      if (!key_elem.has_value()) {
        return nullopt;
      }
      pair<string, bencodeElem> my_pair{};
      key = get<string>(*key_elem.value().data);
      current_indent += key_elem.value().calculateStringSize();
      my_pair.first = key;

      optional<bencodeElem> &&value_elem =
          deserialize(param.substr(current_indent));
      if (!value_elem.has_value()) {
        return nullopt;
      }
      my_pair.second = value_elem.value();
      current_indent += value_elem.value().calculateStringSize();
      ref.insert(my_pair);
    } while (getKeyFromChar(param[current_indent]) != bencodeKeySymbols::end);
    return result;
  }
  default:
    return nullopt;
    break;
  }
}
inline bencodeKeySymbols TorrentClient::getKeyFromChar(char param) {
  switch (param) {
  case 'i':
    return bencodeKeySymbols::intstart;
    break;
  case 'l':
    return bencodeKeySymbols::liststart;
    break;
  case 'd':
    return bencodeKeySymbols::mapstart;
    break;
  case 'e':
    return bencodeKeySymbols::end;
    break;
  default:
    if (isdigit(static_cast<unsigned char>(param)))
      return bencodeKeySymbols::stringstart;
  }
  throw std::runtime_error(string{"getKeyFromChar error: unknown character '"} +
                           param + "'");
}
