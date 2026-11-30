#pragma once
#include <optional>
#include <parser/readers/DataReader.hpp>

class iparserTests;

namespace TorrentClient {
/**
 * @brief Checks opened file if it is a correct .torrent format file
 *
 * @param input object to check
 * @return nullopt if CORRECT, string with error message if INCORRECT
 */
std::optional<std::string> runFileChecks(const DataReader& input);

/**
 * @brief Function that generates a vector of offsets at which bencode
 * properties in a given string start
 *
 * @param param string_view in a bencode format
 *
 */
std::optional<std::vector<std::pair<uint32_t, uint32_t>>> getBMarkup(
    std::string_view param);
}  // namespace TorrentClient
