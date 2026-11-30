#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <parser/torrent_files/torrent_file.hpp>
#include "parser/bencodeparse.hpp"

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
  auto testFiles =
      GENERATE(realTorrentpath, realTorrentpath2, announceTorrentPath);

  SECTION("Read and deserialise " + testFiles.string()) {
    DataReader reader{testFiles};
    INFO("DataReader is initialised with " + testFiles.string());
    if (!reader.is_open()) {
      FAIL("File stream on file " + reader.UsedFilePath().string() +
           "\n could not open");
    }
    if (!reader.is_good()) {
      FAIL("File stream on file " + reader.UsedFilePath().string() +
           "\n is not good");
    }
    INFO("File stream on file " + reader.UsedFilePath().string() +
         "\n is open and good");
    auto fileCheckResult = runFileChecks(reader);
    if (fileCheckResult) {
      FAIL(fileCheckResult.value());
    }
    INFO("File checks successful");
    const auto data = reader.get_whole_file();
    REQUIRE(data.has_value());
    auto deserialisedData = deserialize(string{data->begin(), data->end()});
    REQUIRE(deserialisedData.has_value());
  }

  auto searchKeys = GENERATE("announce", "info", "pieces");

  SECTION("Initialize torrentFile and find property\n" + string{"File is "} +
          testFiles.string() + "\nSearch key is " + '\"' + searchKeys + '\"') {
    INFO("Initializing torrentFile with " + testFiles.string());
    torrentFile torrent{testFiles};
    INFO("successful");
    INFO("Performing search with key " + string{searchKeys});
    auto searchResult = torrent.find(searchKeys);
    REQUIRE(searchResult);
    INFO("search successful");
    REQUIRE(searchResult->second != nullptr);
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

METHOD_AS_TEST_CASE(torrentFile_tests::DFSearchBencode_test,
                    "DFSearchBencode_test", "[parser][member][torrent_file]");
