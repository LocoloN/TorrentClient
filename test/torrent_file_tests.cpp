#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <parser/torrent_files/torrent_file.hpp>

using namespace std;
using namespace TorrentClient;

const std::filesystem::path txtpath = "../test/testfiles/testfile.txt";
const std::filesystem::path wrongFormatpath =
    "../test/testfiles/wrongformat.torrent";
const std::filesystem::path fakeTorrentpath = "../test/testfiles/fake.torrent";
const std::filesystem::path realTorrentpath = "../test/testfiles/real.torrent";
const std::filesystem::path realTorrentpath2 =
    "../test/testfiles/real2.torrent";
const std::filesystem::path announceTorrentPath =
    "../test/testfiles/announce.torrent";

torrentFile initTorrentFileOnPath(filesystem::path _path) {
  INFO("Initializing torrentFile with parameter " + _path.string());
  torrentFile file{realTorrentpath};
  INFO("torrentFile initialised with parameter " + _path.string());
  return file;
}

class torrentFile_tests {
private:
protected:
public:
  void DFSearchBencode_test() {
    auto file = initTorrentFileOnPath(realTorrentpath);
    auto searchResult = DFSearchBencode(file.data, "announce");
    REQUIRE(searchResult.second);
  }
};

TEST_CASE("General torrentFile test", "[parser][member][torrentFile]") {

  auto file = initTorrentFileOnPath(announceTorrentPath);
  SECTION("Try to open and read " + announceTorrentPath.string()) {

    string searchKeyAnnounce{"announce"};
    INFO("Performing search on " + announceTorrentPath.string() +
         " with parameter " + searchKeyAnnounce);
    auto searchResult = file.find(searchKeyAnnounce);
    INFO("Search function finished without exceptions");
    REQUIRE(searchResult.has_value());
    INFO("searchResult has some value inside an optional");
    REQUIRE(searchResult->second);
    INFO("searchResult has value behind pointer");

    INFO(searchResult->second->serialize());
  }

  SECTION("Try to open and read " + realTorrentpath.string()) {
    string searchKeyAnnounce{"announce"};
    INFO("Performing search on " + realTorrentpath.string() +
         " with parameter " + searchKeyAnnounce);
    auto file = initTorrentFileOnPath(realTorrentpath);
    auto searchResult = file.find(searchKeyAnnounce);
    INFO("Search function finished without exceptions");
    REQUIRE(searchResult.has_value());
    INFO("searchResult has some value inside an optional");
    REQUIRE(searchResult->second);
    INFO("searchResult has value behind pointer");

    INFO(searchResult->second->serialize());
  }
}
TEST_CASE("Open and read file with torrentFile::find<T>(string)",
          "[parser][member][torrentFile]") {
  auto file = initTorrentFileOnPath(realTorrentpath);
  string searchKey{""};
  INFO("Test govna, napisan ploho");
  SECTION("searchKey = info, T = bencodeDict") {
    searchKey = "info";

    INFO("Performing search on " + realTorrentpath.string() +
         " with parameter " + searchKey);
    auto searchResult = file.find<bencodeDict>(searchKey);

    INFO("Search function finished without exceptions");
    REQUIRE(searchResult.has_value());
    INFO("searchResult has some value inside an optional");
    REQUIRE(searchResult);
    INFO("searchResult has value behind pointer");
  }

  SECTION("searchKey = announce, T = string") {
    searchKey = "announce";
    INFO("Performing search on " + realTorrentpath.string() +
         " with parameter " + searchKey);
    auto searchResult = file.find<string>(searchKey);

    INFO("Search function finished without exceptions");
    REQUIRE(searchResult.has_value());
    INFO("searchResult has some value inside an optional");
    REQUIRE(searchResult);
    INFO("searchResult has value behind pointer");
  }
}
