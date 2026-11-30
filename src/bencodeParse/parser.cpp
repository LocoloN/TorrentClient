#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iosfwd>
#include <parser/bencodeparse.hpp>
#include <stack>
#include <string>
#include "parser/bencodeElem.hpp"

using namespace std;
using namespace TorrentClient;

struct streamState {
  ifstream& stream;
  streampos initialPos;
  ios_base::iostate initialFlag;
  bool canceled{false};

  streamState(ifstream& _input)
      : stream(_input),
        initialPos(_input.tellg()),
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
  auto first = deserialize(bencode_line);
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

std::optional<std::string> TorrentClient::runFileChecks(
    const DataReader& input) {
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

std::optional<int64_t> TorrentClient::deserialize_int(std::string_view str) {
  if (str[0] != 'i')
    throw runtime_error("bencode deserialization error, wrong int format");

  auto end_pos_ptr = memchr(str.data(), 'e', str.length());
  size_t end_pos = reinterpret_cast<const char*>(end_pos_ptr) - str.data();
  if (end_pos == string::npos)
    return nullopt;

  auto paramSubstr = str.substr(1, end_pos - 1);
  if (paramSubstr.size() > 1 && paramSubstr[0] == '0')
    return nullopt;
  if (paramSubstr.size() > 1 && paramSubstr[0] == '-' && paramSubstr[1] == '0')
    return nullopt;

  optional<int64_t> result{};
  try {
    result = stoll(string{paramSubstr});  // i _ _ _ e
    return result;

  } catch (exception ex) {
    return nullopt;
  }
}

std::optional<std::string> TorrentClient::deserialize_str(
    std::string_view str) {
  // searching for ':' delimeter symbol
  auto delimeter_ptr = memchr(str.data(), ':', str.length());
  if (delimeter_ptr == nullptr) {
    return nullopt;
  }
  size_t delimeter_pos =
      reinterpret_cast<const char*>(delimeter_ptr) - str.data();
  auto length_of_param_string{getStringPropLength(str, delimeter_pos)};
  if (!length_of_param_string.has_value() ||
      *length_of_param_string + 2 > str.length()) {
    return nullopt;
  }
  string buffer{str.substr(delimeter_pos + 1, length_of_param_string.value())};

  return buffer;
}

std::optional<bencodeList> TorrentClient::deserialize_list(
    std::string_view str) {
  size_t current_indent = 1;
  if (str[0] != 'l')
    throw runtime_error("bencode deserialization error, wrong list format");
  bencodeList result{};
  optional<bencodeElem> temp;

  while (current_indent < str.length() && str[current_indent] != 'e') {
    temp = deserialize(str.substr(current_indent));
    if (!temp.has_value()) {
      return nullopt;
    }

    result.push_back(temp.value());
    current_indent += result.back().calculateStringSize();
  };
  return result;
}

std::optional<bencodeDict> TorrentClient::deserialize_dict(
    std::string_view str) {
  size_t current_indent = 1;
  bencodeDict result{};
  string key{""};

  do {
    if (current_indent < str.length()) {
      if ((getKeyFromChar(str[current_indent]) == bencodeKeySymbols::end)) {
        return result;
      }
      if (getKeyFromChar(str[current_indent]) !=
          bencodeKeySymbols::stringstart) {
        return nullopt;
      }
    }
    optional<string>&& key_elem = deserialize_str(str.substr(current_indent));
    if (!key_elem.has_value()) {

      return nullopt;
    }
    pair<string, bencodeElem> my_pair{};
    {
      auto len = key_elem.value().length();
      current_indent += floor(log10(len) + 2) + len;
    }

    my_pair.first = key_elem.value();

    // value part
    optional<bencodeElem>&& value_elem =
        deserialize(str.substr(current_indent));
    if (!value_elem.has_value()) {
      return nullopt;
    }
    my_pair.second = value_elem.value();
    current_indent += value_elem.value().calculateStringSize();
    result.insert(my_pair);
  } while (getKeyFromChar(str[current_indent]) != bencodeKeySymbols::end);
  return result;
}

std::optional<bencodeElem> TorrentClient::deserialize(
    const std::string_view& param) {
  if (param.length() < 2)
    return nullopt;

  switch (getKeyFromChar(param[0])) {
    case bencodeKeySymbols::stringstart: {
      auto result_deser = deserialize_str(param);
      if (result_deser.has_value()) {
        return bencodeElem{result_deser.value()};
      }
      break;
    }
    case bencodeKeySymbols::intstart: {
      auto result_deser = deserialize_int(param);
      if (result_deser.has_value()) {
        return bencodeElem{result_deser.value()};
      }
      break;
    }
    case bencodeKeySymbols::liststart: {
      auto result = deserialize_list(param);

      if (result.has_value()) {
        return bencodeElem{result.value()};
      }
      break;
    }

    case bencodeKeySymbols::mapstart: {
      auto result = deserialize_dict(param);
      if (result.has_value()) {
        return bencodeElem{result.value()};
      }
      break;
    }
    default:
      return nullopt;
      break;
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
  return bencodeKeySymbols::invalid;
}

std::optional<std::vector<std::pair<uint32_t, uint32_t>>>
TorrentClient::getBMarkup(std::string_view param) {
  using pairType = std::pair<uint32_t, uint32_t>;
  size_t test_val = param.length();
  std::vector<pairType> result{};
  result.reserve(512);

  stack<size_t> container_context{};
  for (size_t i{0}; i < param.length(); i++) {
    switch (getKeyFromChar(param.at(i))) {
      case bencodeKeySymbols::intstart: {
        pairType current_int_markup{};
        current_int_markup.first = i;
        auto end_pos = memchr(param.data() + i, 'e', param.length() - i);
        if (!end_pos) {
          return nullopt;
        }

        i = reinterpret_cast<const char*>(end_pos) - param.data();
        current_int_markup.second = i;
        result.push_back(current_int_markup);
        break;
      }
      case TorrentClient::bencodeKeySymbols::stringstart: {
        pairType current_string_markup{i, 0};
        auto delimeter_pos_void_ptr =
            memchr(param.data() + i, ':', param.length() - i);
        if (!delimeter_pos_void_ptr) {
          return nullopt;
        }
        uint32_t delimeter_pos =
            reinterpret_cast<const char*>(delimeter_pos_void_ptr) -
            param.data();
        auto stringPropLength =
            getStringPropLength(param.substr(i), delimeter_pos - i);
        if (!stringPropLength.has_value()) {
          return nullopt;
        }

        current_string_markup.second = delimeter_pos + stringPropLength.value();
        result.push_back(current_string_markup);
        i = delimeter_pos + stringPropLength.value();
        break;
      }
      case TorrentClient::bencodeKeySymbols::end: {
        if (container_context.empty()) {
          return nullopt;
        }
        result[container_context.top()].second = i;
        container_context.pop();
        break;
      }
      default: {
        result.push_back(pairType{i, 0});
        container_context.push(result.size() - 1);
        break;
      }
      case TorrentClient::bencodeKeySymbols::invalid: {
      }
    }
  }
  return result;
}
