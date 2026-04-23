#include <parser/bencodeparse.hpp>
#include <parser/torrent_files/lazyTorrentFile.hpp>
#include <parser/torrent_files/torrent_file_base.hpp>

using namespace TorrentClient;
using namespace std;

lazyInfo::lazyInfo(long unsigned int piecelength, std::string _pieces,
                   std::string _name,
                   std::map<long int, std::filesystem::path> _files) {}

lazyTorrentFile::lazyTorrentFile(std::vector<std::string> announce,
                                 std::string _comment, std::string created_by,
                                 std::time_t creation_date) {}

std::vector<std::string> lazyTorrentFile::announce() const noexcept {
  throw std::runtime_error("not implemented");
  return std::vector<std::string>();
}
std::unique_ptr<info> lazyTorrentFile::info_get() const noexcept {
  throw std::runtime_error("not implemented");
}
std::string lazyTorrentFile::comment() const noexcept {
  throw std::runtime_error("not implemented");
  return std::string();
}
std::string lazyTorrentFile::created_by() const noexcept {
  throw std::runtime_error("not implemented");
  return std::string();
}
std::time_t lazyTorrentFile::creation_date() const noexcept {
  throw std::runtime_error("not implemented");
  return std::time_t();
}
