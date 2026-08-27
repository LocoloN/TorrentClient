#pragma once

#include "parser/bencodeElem.hpp"
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace TorrentClient {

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
  bencodeElem data;
  const info &_info;
  const std::string_view &_passkey = "";
  const unsigned int _amountOfUrls = 0;
  std::filesystem::path _file_path = "";
  const std::vector<std::string> &_announce;
  const std::string_view &_comment;
  const std::string_view _created_by;

private:
public:
  torrentFile() noexcept;
  torrentFile(bencodeElem &&param) noexcept;
  torrentFile(const torrentFile &param) noexcept = default;
  torrentFile(torrentFile &&param) noexcept = default;
  torrentFile &operator=(const torrentFile &param) noexcept = default;
  torrentFile &operator=(torrentFile &&param) noexcept = default;

  virtual ~torrentFile() = 0;

  inline std::filesystem::path file_path() const { return _file_path; };
  virtual std::shared_ptr<info> info_get() const = 0;
  virtual std::vector<std::string> announce() const = 0;
  virtual std::string comment() const = 0;
  virtual std::string created_by() const = 0;
  virtual std::time_t creation_date() const = 0;
};

} // namespace TorrentClient
