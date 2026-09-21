#include <iostream>
#include <parser/torrent_files/torrent_file.hpp>

using namespace std;
using namespace TorrentClient;

int main(int argc, char *argv[]) {
  // TODO:Cover this issue using tests
  if (argc != 3) {

    cout << "Wrong argument count, should be 3\n";
    return 1;
  }

  std::filesystem::path filePath{argv[1]};
  string searchKey{argv[2]};

  try {
    torrentFile file{filePath};
    const auto &searchResult = file.find(searchKey);
    if (!searchResult.has_value()) {
      cout << "Could not find " + searchKey + '\n';
      return 1;
    }
    cout << searchResult->second->serialize() << '\n';
  } catch (exception &ex) {
    cout << "Execution failed, got exception " << ex.what() << '\n';
    return 1;
  }
  cout << "";
  return 0;
}
