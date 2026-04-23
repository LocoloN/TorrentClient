#include <parser/torrent_files/torrent_file_base.hpp>

using namespace TorrentClient;
using namespace std;

std::unique_ptr<torrentFile>
create(TorrentClient::TorrentFiletype torrent_type, unique_ptr<info> _info,
       std::string_view _announce = "", std::string_view _comment = "",
       std::string _created_by = "", std::time_t _creation_date = 0) noexcept {
  switch (torrent_type) {
  case TorrentClient::TorrentFiletype::empty: {
    return nullptr;
    break;
  }
  case TorrentClient::TorrentFiletype::simple: {
    break;
  }
  case TorrentClient::TorrentFiletype::lazy: {
    return nullptr;
    break;
  }
  }
  return nullptr;
}
