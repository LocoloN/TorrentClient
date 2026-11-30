#include <iostream>
#include <parser/torrent_files/torrent_file.hpp>

using namespace std;
using namespace TorrentClient;

int main(int argc, char* argv[]) {

  if (argc != 3)
    return 0;

  std::filesystem::path path{argv[1]};
  if (!std::filesystem::exists(path))
    return 1;
  try {
    torrentFile torrent{path};
    const auto&& searchResult = torrent.find(argv[2]);
    if (!searchResult)
      return 1;
    cout << searchResult->second->serialize() << "\n";
  } catch (const exception& ex) {
    cout << &ex.what()['\n'];
  }
  return 0;
}
