#pragma once

#include "parser/bencodeElem.hpp"
#include <filesystem>
#include <map>
#include <memory>
#include <parser/readers/DataReader.hpp>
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
  std::unique_ptr<DataReader> reader{nullptr};
  const bencodeDict data;
  bencodeElem *_passkey{nullptr};
  bencodeElem *_info{nullptr};
  unsigned int _amountOfUrls{0};
  std::filesystem::path _file_path;
  std::vector<std::string> _announce{};
  bencodeElem *_comment{nullptr};
  bencodeElem *_created_by;

private:
  bencodeDict buildData(std::filesystem::path path);

public:
  torrentFile() noexcept = delete;
  torrentFile(std::filesystem::path path);
  torrentFile(const torrentFile &param);
  torrentFile(torrentFile &&param);
  torrentFile &operator=(const torrentFile &param) noexcept = delete;
  torrentFile &operator=(torrentFile &&param) noexcept = delete;

  virtual ~torrentFile() = 0;
  // TODO: ДОПИСАТЬ ВСЁ ЧТО НИЖЕ, ЕЩЁ ПОКРЫТЬ ТЕСТАМИ ВЕСЬ КЛАСС
  inline std::filesystem::path file_path() const { return _file_path; };
  std::pair<std::string, bencodeElem> getProperty(std::string_view key);
  std::vector<std::string> announce() const;
  std::string comment() const;
  std::time_t creation_date() const;
};

} // namespace TorrentClient
