#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <vector>

using namespace std;

class DataReader_tests;

// class DataReader;

namespace TorrentClient {
class DataReader {
 protected:
  mutable ifstream input{};
  friend class ::DataReader_tests;
  std::filesystem::path used_file_path{""};
  std::optional<size_t> read_into(char* dest, std::size_t size,
                                  streampos offset) const noexcept;

 private:
 public:
  DataReader() = default;
  ~DataReader() = default;
  DataReader(std::filesystem::path path);
  DataReader(const DataReader& param) noexcept = delete;
  DataReader(DataReader&& param) noexcept;
  DataReader& operator=(const DataReader& param) noexcept = delete;
  DataReader& operator=(DataReader&& param) noexcept;

  inline bool is_good() const { return input.good(); };

  inline streamsize gcount() const noexcept { return input.gcount(); };

  bool is_open() const noexcept { return input.is_open(); }

  bool open_file(const std::filesystem::path& path) noexcept;
  void close_file() noexcept;
  optional<unsigned char> operator[](
      const std::streampos& index) const noexcept;
  optional<vector<unsigned char>> get_block(streampos offset,
                                            std::size_t size) const noexcept;
  optional<std::string> get_block_str(streampos offset,
                                      std::size_t size) const noexcept;

  inline std::filesystem::path UsedFilePath() const noexcept {
    return used_file_path;
  }

  optional<vector<unsigned char>> get_whole_file() const noexcept;
  optional<std::string> get_whole_file_as_str() const noexcept;
};
}  // namespace TorrentClient
