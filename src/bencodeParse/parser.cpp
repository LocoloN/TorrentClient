#include "parser/bencodeElem.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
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

std::optional<std::string>
TorrentClient::runFileChecks(const DataReader &input) {
  if (!input.is_open())
    return input.UsedFilePath().u8string() + " file is not open";

  string extension = input.UsedFilePath().extension().string();
  std::transform(extension.begin(), extension.end(), extension.begin(),
                 ::tolower);
  if (extension != ".torrent") {
    return (input.UsedFilePath().u8string() + " not a .torrent file");
  }

  if (std::filesystem::file_size(input.UsedFilePath()) > (512 * 1024))
    return input.UsedFilePath().string() + " file too big";

  auto firstChar = input.operator[](0);
  std::string errorMsg = "Invalid torrent file: expected 'd', got '";
  if (!firstChar.has_value())
    errorMsg += "EOF";
  else if (firstChar.value() != 'd') {
    errorMsg += static_cast<char>(firstChar.value());
    errorMsg += "'";
    return errorMsg;
  }
  return nullopt;
}
optional<bencodeElem>
TorrentClient::deserialize_simple(const std::string_view &param) {
  if (param.length() < 2)
    return nullopt;
  size_t current_indent = 1;
  switch (getKeyFromChar(param[0])) {
  case bencodeKeySymbols::stringstart: {
    auto delimeter_ptr = memchr(param.data(), ':', param.length());
    if (delimeter_ptr == nullptr) {
      return nullopt;
    }
    size_t delimeter_pos =
        reinterpret_cast<const char *>(delimeter_ptr) - param.data();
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

    auto end_pos_ptr = memchr(param.data(), 'e', param.length());
    size_t end_pos = reinterpret_cast<const char *>(end_pos_ptr) - param.data();
    if (end_pos == string::npos)
      return nullopt;

    auto paramSubstr = param.substr(1, end_pos - 1);
    if (paramSubstr.size() > 1 && paramSubstr[0] == '0')
      return nullopt;
    if (paramSubstr.size() > 1 && paramSubstr[0] == '-' &&
        paramSubstr[1] == '0')
      return nullopt;

    optional<int64_t> result{};
    try {
      result = stoll(string{paramSubstr}); // i _ _ _ e
      return bencodeElem{result.value()};

    } catch (exception ex) {
      return nullopt;
    }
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

    while (current_indent < param.length() && param[current_indent] != 'e') {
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
      if (current_indent < param.length()) {
        if ((getKeyFromChar(param[current_indent]) == bencodeKeySymbols::end)) {
          return result;
        }
        if (getKeyFromChar(param[current_indent]) !=
            bencodeKeySymbols::stringstart) {
          return nullopt;
        }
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
std::optional<bencodeElem>
TorrentClient::deserialize(const BMarkupNode &param) {
  switch (param.type) {
  case TorrentClient::bencodeKeySymbols::liststart: {
    const auto &quickRef = get_if<std::vector<BMarkupNode>>(&param.storage);
    if (!quickRef) {
      return nullopt;
    }

    bencodeElem resultList{bencodeList{}};
    optional<bencodeElem> deserElemVal{};
    for (const auto &item : *quickRef) {
      deserElemVal = deserialize(item.raw);
      if (deserElemVal) {
        resultList.list()->push_back(deserElemVal.value());

      } else {
        return nullopt;
      }
    }
    break;
  }
  case TorrentClient::bencodeKeySymbols::mapstart: {
    // TODO: DODELAT
    return nullopt;
    break;
  }
  case TorrentClient::bencodeKeySymbols::end: {
    return nullopt;
    break;
  }
  default: {
    return deserialize(param.raw);
    break;
  }
  }
  return nullopt;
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

std::optional<std::vector<uint32_t>>
TorrentClient::getBMarkup(std::string_view param) {
  std::vector<uint32_t> result{};
  result.reserve(128);
  uint32_t current_offset{0};

  for (uint32_t i{0}; i < param.length(); i++) {
    switch (getKeyFromChar(param.at(i))) {
    case bencodeKeySymbols::intstart: {
      result.push_back(i);

      auto pos = memchr(param.data() + i, 'e', param.length() - i);
      if (!pos) {
        return nullopt;
      }

      i = static_cast<const char *>(pos) - param.data();
      break;
    }
    case TorrentClient::bencodeKeySymbols::stringstart: {
      result.push_back(i);

      auto rawPos = memchr(param.data() + i, ':', param.length() - i);
      if (!rawPos) {
        return nullopt;
      }
      uint32_t pos = static_cast<const char *>(rawPos) - param.data() + 1;
      auto stringPropLength = getStringPropLength(param.substr(i), pos);
      if (!stringPropLength.has_value()) {
        return nullopt;
      }

      i += *stringPropLength;
      break;
    }
    case TorrentClient::bencodeKeySymbols::end: {

      break;
    }
    default: {
      result.push_back(i);
      break;
    }
    }
  }
  return result;
}
