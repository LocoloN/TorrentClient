#pragma once

#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <parser/readers/DataReader.hpp>
#include <string>
#include <variant>
#include <vector>

namespace TorrentClient {

class bencodeElem;
using markupPair = std::pair<uint32_t, uint32_t>;
using bencodeList = std::vector<bencodeElem>;
/// @brief keys should be ordered lexicographicaly
using bencodeDict = std::map<std::string, bencodeElem>;
using bencodeDataType =
    std::variant<std::string, int64_t, bencodeList, bencodeDict>;
/// @brief stringstart = 0, intstart = 1, liststart = 2, mapstart = 3, end = 4
enum struct bencodeKeySymbols : uint8_t {
  stringstart = 0,  // <length of string>:<string itself>
  intstart = 1,     // i<integer>e
  liststart = 2,    // l<other bencode types>e
  mapstart = 3,     // d<bencode string><other bencode types>e keys should be
                    // lexicographicaly ordered lexicographicaly
  end = 4,
  invalid
};

inline std::string toString(const bencodeKeySymbols symbolVal) {
  switch (symbolVal) {
    case bencodeKeySymbols::intstart:
      return "int";
    case bencodeKeySymbols::stringstart:
      return "string";
    case bencodeKeySymbols::liststart:
      return "list";
    case bencodeKeySymbols::mapstart:
      return "dict";
    case bencodeKeySymbols::end:
      return "end";
    case bencodeKeySymbols::invalid:
      return "invalid";
  }
  return "";
}

/**
 * @brief cuts string into string_view using markup
 *
 * Nested containers are NOT split apart: each nested container
 * is kept whole (including its start and end markers) as a single
 * string_view. In other words, only the current nesting level is sliced.
 *
 * @param raw string parameter to cut
 * @param markup cutting is performed based on this markup
 */
std::vector<std::string_view> slice_to_b_view_list(
    std::string_view raw, const std::vector<markupPair>& markup);

/* @brief cuts string into string_view using markup
 *
 * Nested containers are NOT split apart: each nested container
 * is kept whole (including its start and end markers) as a single
 * string_view. In other words, only the current nesting level is sliced.
 *
 * @param raw string parameter to cut
 */
std::vector<std::string_view> slice_to_b_view_list(std::string_view raw);
/**
 * @brief Extracts substring between pair of indexes
 *
 * @param raw_str string to extract from
 * @param markup pair of indexes
 * @returns substring between two indexes,
 * symbols at indexes are included in result
 */
std::string_view crop_by_markup(const string_view raw_str,
                                std::pair<uint32_t, uint32_t> markup);

/**
 * @brief creates non owning map, constructed on markup
 *
 * @param raw_str original string
 * @param markup substr cropping markup,
 * first element marks the whole map area, all subsequent elements should be
 * containted within the range of first and number of subsequent elements should
 * be a multiple of 2
 */
std::optional<std::map<std::string_view, std::string_view>> get_b_view_map(
    std::string_view raw_str, const vector<markupPair>& markup);
/**
 * @brief gets you a list of all markup pair elements, in a range of given pair
 * can be used to extract markup of elements inside some bencode container
 *
 * @param vec sorted by the first pair element, source vector
 * @param index of element to check
 * @returns vector of markup pairs, the one given as parameter is always included as the first element, empty vector on fail
 */
std::vector<markupPair> find_contained_range(const std::vector<markupPair>& vec,
                                             size_t index);
/**
 * @brief gets you a list of all markup pair elements, in a range of given pair
 * can be used to extract markup of elements inside some bencode container
 *
 * @param vec sorted by the first pair element, souce vector
 * @param pair check inside this element
 * @returns vector of markup pairs, the one given as parameter is always included as the first element, empty vector on fail
 */
std::vector<markupPair> find_contained_range(const std::vector<markupPair>& vec,
                                             const markupPair& pair);

class bencodeElem {
 private:
 public:
  std::unique_ptr<bencodeDataType> data{};
  bencodeElem();
  bencodeElem(const bencodeElem& arg);
  bencodeElem(bencodeElem&& arg) noexcept;
  bencodeElem(const std::string&);
  bencodeElem(const int64_t&);
  bencodeElem(const bencodeList&);
  bencodeElem(const bencodeDict&);
  ~bencodeElem() = default;
  /// @brief returns bencodeKeySymbols value from one of bencodeDataType variant
  /// stored types
  /// @param param used to get bencodeKeySymbol
  /// @return bencodeKeySymbol from param
  [[nodiscard]] bencodeKeySymbols getStoredTypeAsKey() const;

  std::optional<std::string> str() const noexcept;
  std::optional<int64_t> num() const noexcept;
  std::optional<bencodeList> list() const noexcept;
  std::optional<bencodeDict> map() const noexcept;

  /// @brief serialize elem
  /// @return string in bencode format
  [[nodiscard]] std::string serialize() const;
  /// @brief calculates serialized string length without serializing
  //
  [[nodiscard]] size_t calculateStringSize() const;
  bencodeElem& operator=(const bencodeElem&);
  bencodeElem& operator=(bencodeElem&&) noexcept;
  bool operator==(const bencodeElem&) const;
  bool operator!=(const bencodeElem&) const;
};

/// @brief serializes string to bencode format
/// @param param string to serialize
/// @return prepends length of string and symbol ':' according to bencode format
std::string serialize(const std::string_view& param);
/// @brief serializes int to bencode format
/// @param param int to serialize
/// @return string in format 'i' + param + 'e'
std::string serialize(const int64_t& param);
/// @brief used to recursively turn any type from bencode format string to
/// bencodeElem
/// @exception runtime_error if cant deserialise
/// @param param string that starts with one of bencode types
/// @return bencodeElem
std::optional<bencodeElem> deserialize(const std::string_view& param);
std::optional<int64_t> deserialize_int(std::string_view str);
std::optional<std::string> deserialize_str(std::string_view str);
std::optional<bencodeList> deserialize_list(std::string_view str);
std::optional<bencodeDict> deserialize_dict(std::string_view str);

std::optional<std::pair<std::string, bencodeElem>> get_bencode_pair(
    std::string_view bencode_line) noexcept;

/** @brief extracts only length of the string which is contained in bencode form
 * length of string after the ':' symbol
 *
 * @param param bencode string to extract length from
 * @param delimeter_pos can be set to avoid second time searching for ':' symbol
 * @return integer value stored between start of param and ':' delimeter symbol
 */
inline std::optional<size_t> getStringPropLength(
    const std::string_view& param, size_t delimeter_pos = -1) noexcept {
  if (delimeter_pos == -1) {
    auto delimeter_vptr = memchr(param.data(), ':', param.length());
    delimeter_pos =
        (delimeter_vptr != nullptr)
            ? reinterpret_cast<const char*>(delimeter_vptr) - param.data()
            : std::string::npos;
  }
  if (delimeter_pos == std::string::npos || param == "" ||
      param[delimeter_pos] != ':') {
    return std::nullopt;
  }
  std::string len_str{param.substr(0, delimeter_pos)};
  try {
    auto result{stoull(len_str)};
    return result;

  } catch (std::exception ex) {
    return std::nullopt;
  }

  return std::nullopt;
}

///  @brief associates a character with bencode type - ,int, string, list, map
///  works with FIRST character of bencode type
///
///  @param param  parameter
///  @return  associated type
bencodeKeySymbols getKeyFromChar(char param);
/**
 * @brief Searches in bencode tree by given key
 *
 * @param obj object on which the search is performed
 * @param key searching key, should be NOT in bencode format!!!
 * @return pointer to found bencodeElem or nullptr on fail
 */
const std::pair<std::string, const bencodeElem*> DFSearchBencode(
    const bencodeElem& obj, std::string_view key) noexcept;
const std::pair<std::string, const bencodeElem*> DFSearchBencode(
    const bencodeDict& obj, std::string_view key) noexcept;

}  // namespace TorrentClient
