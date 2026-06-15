#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <parser/readers/DataReader.hpp>

using namespace std;
using namespace TorrentClient;

using Catch::Matchers::Equals;

class DataReader_tests {
protected:
  unique_ptr<DataReader> testObj;

  const std::filesystem::path txtpath = "../test/testfiles/testfile.txt";
  const std::filesystem::path wrongFormatpath =
      "../test/testfiles/wrongformat.torrent";
  const std::filesystem::path fakeTorrentpath =
      "../test/testfiles/fake.torrent";
  const std::filesystem::path realTorrentpath =
      "../test/testfiles/real.torrent";

public:
  DataReader_tests() { testObj = make_unique<DataReader>(); }
  DataReader_tests(const std::filesystem::path &path) {
    testObj = make_unique<DataReader>();
    testObj->open_file(path);
  }
};

TEST_CASE_METHOD(DataReader_tests, "DataReader::operator[]_test",
                 "[member][DataReader][get_data]") {
  REQUIRE(testObj->open_file(txtpath));
  REQUIRE(testObj->operator[](2) == 'x');
  REQUIRE(testObj->operator[](3) == 't');
  REQUIRE(testObj->operator[](5) == '0');
}
