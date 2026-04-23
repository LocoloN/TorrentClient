#pragma once
#include <parser/torrent_files/torrent_file_base.hpp>

using namespace TorrentClient;

class infoSimple : virtual public info {
private:
  std::string _pieces = "";
  std::string _name = "";
  std::map<std::filesystem::path, uint64_t> _files = {};

public:
  infoSimple() noexcept = default;
  infoSimple(long unsigned int piece_length, std::string pieces,
             std::string name,
             std::map<std::filesystem::path, uint64_t> files) noexcept;
  infoSimple(const infoSimple &param) noexcept = default;
  infoSimple(infoSimple &&param) noexcept = default;
  infoSimple &operator=(const infoSimple &param) noexcept = default;
  infoSimple &operator=(infoSimple &&param) noexcept = default;
  virtual ~infoSimple() = default;

  virtual std::string_view pieces() const { return _pieces; }
  virtual std::string name() const { return _name; }
  virtual const std::map<std::filesystem::path, uint64_t> &files() const {
    return _files;
  }
};

class torrentFileSimple : virtual public torrentFile {
protected:
private:
  // std::shared_ptr<info> _info;
  // std::string passkey = "";
  // unsigned int _amountOfUrls = 0;
  // std::filesystem::path _file_path = "";

  std::vector<std::string> _announce;
  std::string _comment = "";
  std::string _created_by = "";
  std::time_t _creation_date = 0;

public:
  torrentFileSimple() noexcept;
  torrentFileSimple(std::filesystem::path file_path, const infoSimple &info_,
                    unsigned int amountOfUrls,
                    std::vector<std::string> announce, std::string passkey,
                    std::string comment = "", std::time_t creation_date = 0);
  torrentFileSimple(const torrentFileSimple &param) noexcept = default;
  torrentFileSimple(torrentFileSimple &&param) noexcept = default;
  torrentFileSimple &operator=(const torrentFileSimple &param) noexcept;
  torrentFileSimple &operator=(torrentFileSimple &&param) noexcept;

  virtual ~torrentFileSimple() = default;

  virtual std::shared_ptr<info> info_get() const noexcept { return _info; }
  virtual std::vector<std::string> announce() const noexcept {
    return _announce;
  }
  virtual std::string comment() const noexcept { return _comment; }
  virtual std::string created_by() const noexcept { return _created_by; }
  virtual std::time_t creation_date() const noexcept { return _creation_date; }
};
