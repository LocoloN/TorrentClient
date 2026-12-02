#include "parser/bencodeElem.hpp"
#include <algorithm>
#include <cmath>
#include <memory>
#include <type_traits>
#include <vector>
#include "parser/bencodeparse.hpp"

using namespace std;
using namespace TorrentClient;

std::vector<markupPair> TorrentClient::find_contained_range(
    const std::vector<markupPair>& vec, size_t index) {
  if (index > vec.size()) {
    return vector<markupPair>{};
  }

  const markupPair& ref = vec[index];

  auto end = upper_bound(
      vec.begin() + index + 1, vec.end(), ref.second,
      [](int val, const markupPair& vec) { return val < vec.second; });
  return {vec.begin() + index, end};
}

std::vector<markupPair> TorrentClient::find_contained_range(
    const std::vector<markupPair>& vec, const markupPair& pair) {
  auto iter = std::find(vec.begin(), vec.end(), pair);
  if (iter == vec.end()) {
    return vector<markupPair>{};
  }
  auto index = distance(vec.begin(), iter);
  return find_contained_range(vec, index);
}

template <typename Map>
bool compareMaps(Map const& lhs, Map const& rhs) {
  return lhs.size() == rhs.size() &&
         std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

bencodeElem::bencodeElem() : data(make_unique<bencodeDataType>()) {}

bencodeElem::bencodeElem(const bencodeElem& arg)
    : data(arg.data ? make_unique<bencodeDataType>(*arg.data) : nullptr) {}

bencodeElem::bencodeElem(bencodeElem&& arg) noexcept
    : data(std::move(arg.data)) {}

bencodeElem::bencodeElem(const std::string& arg)
    : data(make_unique<bencodeDataType>(arg)) {}

bencodeElem::bencodeElem(const int64_t& arg)
    : data(make_unique<bencodeDataType>(arg)) {}

bencodeElem::bencodeElem(const bencodeList& arg)
    : data(make_unique<bencodeDataType>(arg)) {};

bencodeElem::bencodeElem(const bencodeDict& arg)
    : data(make_unique<bencodeDataType>(arg)) {}

size_t bencodeElem::calculateStringSize() const {
  switch (getStoredTypeAsKey()) {
    case bencodeKeySymbols::stringstart: {
      auto len = get<string>(*data).length();
      return floor(log10(len) + 2) + len;
    }
    case bencodeKeySymbols::intstart:
      return floor(log10(get<int64_t>(*data)) + 1) + 2;
      break;
    case bencodeKeySymbols::liststart: {
      auto& mylist = get<bencodeList>(*data);
      size_t resultSize(2);
      for (auto const& item : mylist) {
        resultSize += item.calculateStringSize();
      }
      return resultSize;
    }
    case bencodeKeySymbols::mapstart: {
      const bencodeDict& myMap = get<bencodeDict>(*data);
      size_t resultSize{2};
      size_t current{};
      for (auto const& [key, val] : myMap) {
        current = bencodeElem(key).calculateStringSize();
        if (current <= 0)
          throw runtime_error{string{"calculateStringSize error: key "} + key +
                              string{"length is <= 0"}};
        resultSize += current;

        current = val.calculateStringSize();
        if (current <= 0)
          throw runtime_error{string{"calculateStringSize error: val "} +
                              val.serialize() + string{"length is <= 0"}};
        resultSize += current;
      }
      return resultSize;
    }
    default: {
      return size_t(-1);
      break;
    }
  }
  return size_t(-1);
}

std::string bencodeElem::serialize() const {
  switch (getStoredTypeAsKey()) {
    case bencodeKeySymbols::intstart:
      return TorrentClient::serialize(get<int64_t>(*data));
      break;
    case bencodeKeySymbols::stringstart: {
      return TorrentClient::serialize(get<string>(*data));
    }
    case bencodeKeySymbols::liststart: {
      auto& blist = get<bencodeList>(*data);
      string result;
      result.reserve(calculateStringSize());
      result.append("l");
      for (auto&& i : blist) {
        result.append(i.serialize());
      }
      result.append("e");
      return result;
    }

    case bencodeKeySymbols::mapstart: {
      bencodeDict dict = get<bencodeDict>(*data);
      string result;
      result.reserve(calculateStringSize());
      result.append("d");
      for (auto const& [key, val] : dict) {
        result.append(TorrentClient::serialize(key));
        result.append(val.serialize());
      }
      result.append("e");
      return result;
    }
    case bencodeKeySymbols::invalid: {
      return "";
    }
    default:
      return string{""};
      break;
      return string{""};
  }
}

bencodeElem& bencodeElem::operator=(const bencodeElem& arg) {
  *data = *arg.data;
  return *this;
}

bencodeElem& bencodeElem::operator=(bencodeElem&& arg) noexcept {
  data = std::move(arg.data);
  return *this;
}

bool bencodeElem::operator!=(const bencodeElem& param) const {
  return !(*this == param);
}

bool bencodeElem::operator==(const bencodeElem& param) const {
  if (getStoredTypeAsKey() != param.getStoredTypeAsKey())
    return false;

  switch (getStoredTypeAsKey()) {
    case bencodeKeySymbols::stringstart: {
      return *get_if<string>(data.get()) == *get_if<string>(param.data.get());
      break;
    }

    case bencodeKeySymbols::intstart: {
      return *get_if<int64_t>(data.get()) == *get_if<int64_t>(param.data.get());
      break;
    }

    case bencodeKeySymbols::liststart: {
      auto lhs = get_if<bencodeList>(data.get());
      auto rhs = get_if<bencodeList>(param.data.get());
      if (lhs != nullptr && rhs != nullptr) {
        return *lhs == *rhs;
      }
      return false;
      break;
    }

    case bencodeKeySymbols::mapstart: {
      return compareMaps<bencodeDict>(*get_if<bencodeDict>(data.get()),
                                      *get_if<bencodeDict>(param.data.get()));
      break;
    }

    default: {
      return false;
    }
  }
}

std::string TorrentClient::serialize(const std::string_view& param) {
  return to_string(param.length()).append(":").append(param);
}

std::string TorrentClient::serialize(const int64_t& param) {
  return string("i") + to_string(param) + "e";
}

template <typename T>
bencodeKeySymbols getKeyFromType();

template <>
bencodeKeySymbols getKeyFromType<std::string>() {
  return bencodeKeySymbols::stringstart;
}

template <>
bencodeKeySymbols getKeyFromType<int64_t>() {
  return bencodeKeySymbols::intstart;
}

template <>
bencodeKeySymbols getKeyFromType<std::vector<bencodeElem>>() {
  return bencodeKeySymbols::liststart;
}

template <>
bencodeKeySymbols getKeyFromType<std::map<std::string, bencodeElem>>() {
  return bencodeKeySymbols::mapstart;
}

bencodeKeySymbols bencodeElem::getStoredTypeAsKey() const {
  return std::visit(
      [](auto&& arg) -> bencodeKeySymbols {
        return getKeyFromType<std::decay_t<decltype(arg)>>();
      },
      *this->data);
}

const std::pair<std::string, const bencodeElem*> TorrentClient::DFSearchBencode(
    const bencodeElem& obj, std::string_view key) noexcept {
  switch (obj.getStoredTypeAsKey()) {
    case TorrentClient::bencodeKeySymbols::stringstart: {
      if (get<string>(*obj.data) == key) {
        return make_pair(string{key}, &obj);
      } else {
        return make_pair(string{key}, nullptr);
      }
      break;
    }
    case TorrentClient::bencodeKeySymbols::intstart: {
      if (to_string(get<int64_t>(*obj.data)) == key) {
        return make_pair(string{key}, &obj);
      } else {
        return make_pair(string{key}, nullptr);
      }
      break;
    }
    case TorrentClient::bencodeKeySymbols::liststart: {
      const bencodeList& listshortcut = get<bencodeList>(*obj.data);
      for (const auto& item : listshortcut) {
        auto result = DFSearchBencode(item, key);
        if (result.second) {
          return result;
        }
      }
      return make_pair(string{key}, nullptr);

      break;
    }
    case TorrentClient::bencodeKeySymbols::mapstart: {
      const bencodeDict& mapshortcut = get<bencodeDict>(*obj.data);
      for (const auto& item : mapshortcut) {
        if (item.first == key)
          return make_pair(item.first, &item.second);
        auto result = DFSearchBencode(item.second, key);
        if (result.second) {
          return result;
        }
      }
      return make_pair(string{key}, nullptr);
      break;
    }
    default: {
      return make_pair(string{key}, nullptr);
      break;
    }
  }
  return make_pair(string{key}, nullptr);
}

const std::pair<std::string, const bencodeElem*> TorrentClient::DFSearchBencode(
    const bencodeDict& obj, std::string_view key) noexcept {

  for (const auto& item : obj) {
    if (item.first == key)
      return make_pair(item.first, &item.second);
    auto&& result = DFSearchBencode(item.second, key);
    if (result.second) {
      return result;
    }
  }
  return pair<string, const bencodeElem*>{};
}

std::optional<std::string> bencodeElem::str() const noexcept {
  auto result = get_if<std::string>(data.get());
  return (result) ? make_optional<std::string>(*result) : nullopt;
}

std::optional<int64_t> bencodeElem::num() const noexcept {
  auto result = get_if<int64_t>(data.get());
  return (result) ? make_optional<int>(*result) : nullopt;
}

std::optional<bencodeList> bencodeElem::list() const noexcept {
  auto result = get_if<bencodeList>(data.get());
  return (result) ? make_optional<bencodeList>(*result) : nullopt;
}

std::optional<bencodeDict> bencodeElem::map() const noexcept {
  auto result = get_if<bencodeDict>(data.get());
  return (result) ? make_optional<bencodeDict>(*result) : nullopt;
}

std::string_view TorrentClient::crop_by_markup(
    const string_view raw_str, std::pair<uint32_t, uint32_t> markup) {
  auto result = raw_str.substr(markup.first, markup.second - markup.first + 1);
  return result;
}

std::vector<std::string_view> TorrentClient::slice_to_b_view_list(
    std::string_view raw, const std::vector<markupPair>& markup) {
  if (raw.size() < 3 || markup.size() == 0) {
    return {};
  }
  if (markup.size() == 1) {
    return vector<string_view>{crop_by_markup(raw, markup[0])};
  }
  vector<string_view> result_vec{};
  {
    for (size_t i{1}; i < markup.size(); i++) {
      auto currentType = getKeyFromChar(raw[markup[i].first]);
      uint32_t iterations_to_skip{0};

      if (currentType == bencodeKeySymbols::mapstart ||
          currentType == bencodeKeySymbols::liststart) {
        auto range_found = find_contained_range(markup, markup[i]);
        iterations_to_skip += range_found.size() - 1;
      }
      auto& first_i_ref = markup[i].first;
      auto& second_i_ref = markup[i].second;
      result_vec.push_back(
          raw.substr(first_i_ref, second_i_ref - first_i_ref + 1));
      i += iterations_to_skip;
    }
  }
  return result_vec;
}

std::vector<std::string_view> TorrentClient::slice_to_b_view_list(
    std::string_view raw) {
  auto temp = getBMarkup(raw);
  if (!temp.has_value()) {
    return {};
  }
  return slice_to_b_view_list(raw, temp.value());
}

std::optional<std::map<std::string_view, std::string_view>>
TorrentClient::get_b_view_map(std::string_view raw_str,
                              const vector<markupPair>& markup) {}
