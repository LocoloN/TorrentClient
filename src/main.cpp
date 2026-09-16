#include <iostream>
#include <parser/torrent_files/torrent_file.hpp>

using namespace std;
using namespace TorrentClient;

int main() {

  torrentFile testFile{"../test/testfiles/announce.torrent"};
  string searchKey = "announce";
  auto searchResult = testFile.find<int>(searchKey);

  if (!searchResult)
    cout << "Could not find\n";
  else
    cout << searchResult->second;
  return 0;
}
