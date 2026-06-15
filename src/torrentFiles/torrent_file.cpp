#include <parser/torrent_files/torrent_file.hpp>

using namespace TorrentClient;
using namespace std;

std::unique_ptr<torrentFile> create(unique_ptr<info> _info,
                                    std::string_view _announce = "",
                                    std::string_view _comment = "",
                                    std::string _created_by = "",
                                    std::time_t _creation_date = 0) noexcept {
  return nullptr;
}
