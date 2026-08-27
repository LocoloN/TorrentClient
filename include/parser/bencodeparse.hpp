#pragma once
#include "parser/torrent_files/torrent_file.hpp"
#include <filesystem>
#include <memory>
#include <optional>
#include <parser/readers/DataReader.hpp>

class iparserTests;

namespace TorrentClient {
class iparser {
protected:
  friend class ::iparserTests;
  static constexpr int chunkSize = 4096;
  std::unique_ptr<DataReader> input{};

public:
  iparser() = default;
  iparser(std::unique_ptr<DataReader> reader) noexcept;
  iparser(const iparser &parser) = delete;
  iparser(iparser &&param) noexcept;
  virtual ~iparser();

  inline constexpr int get_chunkSize() const;
  /// @brief used to construct bencodeElem from string
  /// @param param string_view that represents one of bencode types
  /// @return bencodeElem
  std::shared_ptr<torrentFile> get_torrent();
  std::shared_ptr<torrentFile> get_torrent(std::filesystem::path file_path);
  /// @brief used to retrieve property position from opened bencode format file
  /// \note sets stream position to returned index
  /// @param param property name
  /// @exception runtime_error when reading error could not find the property
  /// @return index of first character of property in file - 8:announce will
  /// return index of character '8'
  /// @return
  std::optional<std::streampos>
  getPropertyPosition(const std::string_view &param);
  /// @brief checks opened file for .torrent extension and if it is suited for
  /// reading
  /// @exception runtime_error if not a .torrent file, file too big, file is not
  /// open
  /// @return true if everything is ok
  void runFileChecks() const;
  [[nodiscard]] inline bool is_open() const noexcept {
    return input->is_open();
  }
  /// @brief sets openedFilePath property and initializes std::ifstream input
  /// needed for opening file and checking it .torrent format
  /// @param path path to .torrent file
  /// @return true if everything is ok
  iparser &operator=(const iparser &param) noexcept = delete;
  iparser &operator=(iparser &&param) noexcept;
};

} // namespace TorrentClient
