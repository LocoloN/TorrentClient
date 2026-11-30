#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <parser/readers/DataReader.hpp>

using namespace std;
using namespace TorrentClient;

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

  DataReader_tests(const std::filesystem::path& path) {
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

TEST_CASE_METHOD(DataReader_tests, "DataReader::get_whole_file test",
                 "[member][DataReader][get_data]") {
  testObj->open_file(txtpath);
  INFO(string("Opening ") + txtpath.string());
  REQUIRE(testObj->is_open());
  INFO("File " + txtpath.string() + " is open");

  SECTION("Reading whole file " + txtpath.string()) {
    auto result = testObj->get_whole_file();
    REQUIRE(result.has_value());
    INFO("Reading successful");
    REQUIRE(result->size() == filesystem::file_size(txtpath));
  }
  SECTION("Reading whole file as string " + txtpath.string()) {
    auto result = testObj->get_whole_file_as_str();
    REQUIRE(result.has_value());
    INFO("Reading successful");
    REQUIRE(result->length() == filesystem::file_size(txtpath));
  }
}
