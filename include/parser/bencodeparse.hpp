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
std::optional<std::string> runFileChecks(const DataReader &input);

} // namespace TorrentClient
