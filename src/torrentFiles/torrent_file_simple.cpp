#include <parser/torrent_files/torrent_file_simple.hpp>

using namespace TorrentClient;
using namespace std;

infoSimple::infoSimple(
    long unsigned int piece_length, std::string pieces, std::string name,
    std::map<std::filesystem::path, uint64_t> files) noexcept {
  _piece_length = piece_length;
  _pieces = pieces;
  _name = name;
  _files = files;
}

torrentFileSimple::torrentFileSimple(std::filesystem::path file_path,
                                     const infoSimple &info_,
                                     unsigned int amountOfUrls,
                                     std::vector<std::string> announce,
                                     std::string passkey, std::string comment,
                                     std::time_t creation_date) {
  _file_path = file_path;
  _info = make_shared<infoSimple>(info_);
  _amountOfUrls = amountOfUrls;
  _announce = announce;
  torrentFile::_passkey = passkey;
  _comment = comment;
  _creation_date = creation_date;
}
