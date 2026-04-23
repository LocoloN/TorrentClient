#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace TorrentClient {

enum TorrentFiletype {
  empty = 0,
  simple = 1,
  lazy = 2,
};

class info {
protected:
  long unsigned int _piece_length = 0;

public:
  info() noexcept = default;
  info(const info &param) noexcept = default;
  info(info &&param) noexcept = default;
  info &operator=(const info &param) noexcept = default;
  info &operator=(info &&param) noexcept = default;
  virtual ~info() = default;

  virtual long unsigned int piece_length() const { return _piece_length; }
  virtual std::string_view pieces() const = 0;
  virtual std::string name() const = 0;
  virtual const std::map<std::filesystem::path, uint64_t> &files() const = 0;
};

class torrentFile {
protected:
  std::shared_ptr<info> _info;
  std::string _passkey = "";
  unsigned int _amountOfUrls = 0;
  std::filesystem::path _file_path = "";

private:
public:
  torrentFile() noexcept;
  torrentFile(const torrentFile &param) noexcept = default;
  torrentFile(torrentFile &&param) noexcept = default;
  torrentFile &operator=(const torrentFile &param) noexcept = default;
  torrentFile &operator=(torrentFile &&param) noexcept = default;

  virtual ~torrentFile() = 0;

  static std::unique_ptr<torrentFile>
  create(TorrentClient::TorrentFiletype torrent_type, const info &file_info,
         const std::vector<std::string> &announce_list,
         std::optional<std::string> comment = std::nullopt,
         std::optional<std::string> created_by = std::nullopt,
         std::optional<std::time_t> creation_date = std::nullopt) noexcept;

  inline std::filesystem::path file_path() const { return _file_path; };
  virtual std::shared_ptr<info> info_get() const = 0;
  virtual std::vector<std::string> announce() const = 0;
  virtual std::string comment() const = 0;
  virtual std::string created_by() const = 0;
  virtual std::time_t creation_date() const = 0;
};

} // namespace TorrentClient
