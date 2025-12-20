#include "parser/bencodeparse.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <variant>

using namespace std;
using namespace TorrentClient;

bencodeElem *fakeSequence;

class iparserTests {
public:
  iparser testObj;

  iparserTests() : testObj(DataReader::create(readerType::simple)) {}

  const std::filesystem::path txtpath = "../test/testfiles/testfile.txt";
  const std::filesystem::path wrongFormatpath =
      "../test/testfiles/wrongformat.torrent";
  const std::filesystem::path fakeTorrentpath =
      "../test/testfiles/fake.torrent";
  const std::filesystem::path realTorrentpath =
      "../test/testfiles/Ultrakill.torrent";

  bool fakeTorrentCanBeRead(const std::filesystem::path &torrentPath) {
    testObj.input->open_file(fakeTorrentpath);
    testObj.input->is_good();
    return true;
  }
  inline bencodeKeySymbols getKeyFromCharTest(const char &param) {
    return getKeyFromChar(param);
  }
};

bool serialize_test(const bencodeElem &elem, string comp) {
  string result = elem.serialize();
  if (result != comp) {
    FAIL(("Wrong serialisation result, expected " + comp + " got " + result));
  }
  return result == comp;
  return false;
}

bool calculateStringSize_test(const bencodeElem elem, size_t comp) {
  size_t result(elem.calculateStringSize());
  REQUIRE(result == comp);
  if (result != comp) {
    throw runtime_error(string("calculateStringSize error, expected ") +=
                        to_string(comp) += string(" got ") +=
                        to_string(result));
  }
  return true;
}

bool deserialize_test(const string_view &param,
                      const optional<bencodeElem> &comp) {
  auto opt{deserialize(param)};
  if (!opt.has_value())
    return false;
  auto &&test_elem{opt.value()};
  INFO(string{"deserialized param is " + opt.value().serialize()});

  if (test_elem.getStoredTypeAsKey() != comp->getStoredTypeAsKey()) {
    throw runtime_error{"Type mismatch: expected " +
                        to_string(comp->getStoredTypeAsKey()) + " got " +
                        to_string(test_elem.getStoredTypeAsKey())};
  }

  switch (test_elem.getStoredTypeAsKey()) {
  case bencodeKeySymbols::stringstart: {
    auto comp_val = get_if<string>(comp->data.get());
    auto test_val = get_if<string>(test_elem.data.get());
    INFO(string{"comp_val is \""} + *comp_val + "\"");
    INFO(string{"test_val is \""} + *test_val + "\"");
    if (!comp_val) {
      INFO(string{"Deserialisation error: stringstart comp_val is nullptr"});
      return false;
    }
    if (!test_val) {
      INFO(string{"Deserialisation error: stringstart test_val is nullptr"});
      return false;
    }

    if (test_elem != comp) {

      INFO(string{"wrong deserialization:  expected "} + *comp_val +
           string{" got "} + *test_val);
      return false;
    }
    return true;
  }
  case bencodeKeySymbols::intstart: {
    auto test_val = get_if<int>(test_elem.data.get());
    auto comp_val = get_if<int>(comp->data.get());

    if (!test_val)
      throw runtime_error{
          string{"Deserialisation error: intstart test_val is nullptr"}};
    if (!comp_val)
      throw runtime_error{
          string{"Deserialisation error: intstart comp_val is nullptr"}};

    if (test_elem != comp)
      throw runtime_error{string{"wrong deserialization:  expected "} +
                          to_string(*comp_val) + string{" got "} +
                          to_string(*test_val)};
    return true;
  }
  case bencodeKeySymbols::liststart: {
    auto &test_elem_ref = get<bencodeList>(*test_elem.data);

    if (test_elem.getStoredTypeAsKey() != comp->getStoredTypeAsKey()) {
      FAIL(string{"Error in deserialize_test: deserialized stored type is not "
                  "the same as in comp: expected "} +
           to_string(comp->getStoredTypeAsKey()) + string{"got"} +
           to_string(test_elem.getStoredTypeAsKey()));
    }

    if (test_elem != comp) {
      INFO(string{"wrong deserialization: list"});
      return false;
    }
    size_t i = 0;
    for (auto &&j : get<bencodeList>(*comp->data)) {
      if (test_elem_ref[i] != j)
        FAIL(string{"wrong deserialization: expected "} +
             to_string(get<int>(*comp->data)) + string{" got "} +
             to_string(get<int>(*test_elem.data)));
      i++;
    }
    return true;
  }
  case bencodeKeySymbols::mapstart: {
    auto &test_elem_ref = get<bencodeDict>(*test_elem.data);
    for (const auto &ipair : test_elem_ref) {
      for (const auto &jpair : get<bencodeDict>(*comp->data)) {
        if (ipair.first != jpair.first)
          throw runtime_error{string{"wrong deserialization: expected key "} +
                              jpair.first + string{" got "} + ipair.first};
        if (ipair.second != jpair.second)
          throw runtime_error{string{"wrong deserialization: expected "} +
                              jpair.second.serialize() + string{" got "} +
                              ipair.second.serialize()};
      }
    }
    return true;
  }
  default:
    return false;
    break;
  }
  return true;
}

iparserTests helper;

TEST_CASE_METHOD(iparserTests, "runFileChecks_test", "[parser][member]") {
  INFO("Opening file...");
  testObj.input->open_file(realTorrentpath);
  INFO("Performing file checks (runFileChecks)");
  REQUIRE_NOTHROW(testObj.runFileChecks());
}

TEST_CASE("Get key from bencodeElem variant", "[parser][nonMember]") {

  REQUIRE((bencodeElem(int{123})).getStoredTypeAsKey() ==
          bencodeKeySymbols::intstart);
  REQUIRE((bencodeElem(std::string("test"))).getStoredTypeAsKey() ==
          bencodeKeySymbols::stringstart);
  REQUIRE((bencodeElem(std::vector<bencodeElem>())).getStoredTypeAsKey() ==
          bencodeKeySymbols::liststart);
  REQUIRE((bencodeElem(std::map<std::string, bencodeElem>()))
              .getStoredTypeAsKey() == bencodeKeySymbols::mapstart);
}
TEST_CASE_METHOD(iparserTests, "Get key from char test",
                 "[parser][nonMember]") {
  REQUIRE(getKeyFromCharTest('i') == bencodeKeySymbols::intstart);
  REQUIRE(getKeyFromCharTest('l') == bencodeKeySymbols::liststart);
  REQUIRE(getKeyFromCharTest('d') == bencodeKeySymbols::mapstart);
  REQUIRE(getKeyFromCharTest('e') == bencodeKeySymbols::end);
  CHECK(getKeyFromCharTest('0') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('1') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('2') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('3') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('4') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('5') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('6') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('7') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('8') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromCharTest('9') == bencodeKeySymbols::stringstart);
}
TEST_CASE_METHOD(iparserTests, "Test files exist", "[nonMember]") {
  INFO("CWD: " + std::filesystem::current_path().string());
  REQUIRE(std::filesystem::exists(this->fakeTorrentpath));
  REQUIRE(std::filesystem::exists(this->realTorrentpath));
  REQUIRE(std::filesystem::exists(this->txtpath));
  REQUIRE(std::filesystem::exists(this->wrongFormatpath));
}
TEST_CASE_METHOD(iparserTests, "GetStringPropLength test", "[parser][member]") {
  CHECK(getStringPropLength(string{"0:"}) == 0);
  CHECK(getStringPropLength(string{"1:a"}) == 1);
  CHECK(getStringPropLength(string{"5:aboba"}) == 5);
  CHECK(getStringPropLength(string{"123:asdkjlfh", 123}));
  CHECK_FALSE(getStringPropLength(string{":dfgsdfg"}).has_value());
  CHECK_FALSE(getStringPropLength(string{""}).has_value());
  CHECK_FALSE(getStringPropLength(string{"aboba"}).has_value());
  CHECK_FALSE(getStringPropLength(string{"aboba:"}).has_value());
}
TEST_CASE_METHOD(iparserTests, "Get property position test",
                 "[parser][member]") {
  INFO("Opening file " + realTorrentpath.string());
  testObj.input->open_file(realTorrentpath);
  REQUIRE_NOTHROW(testObj.runFileChecks());
  REQUIRE(testObj.input->is_open());
  INFO("File opened");
  vector<string> vals = {"announce",
                         "publisher-url",
                         "beebo",
                         "beebo2",
                         "Textures20:marble-tile-warm",
                         "created by",
                         "/ann13:announce-listll23:http://"};

  std::optional<std::streampos> pos{};
  std::optional<std::vector<unsigned char>> result{};

  for (auto &item : vals) {
    INFO(" calling getPropertyPosition with argument " + item);
    pos = testObj.getPropertyPosition(item);
    INFO("getPropertyPosition with argument " + item +
         " finished without exceptions");
    if (!pos.has_value()) {
      FAIL("ERROR: Could not find property " + item);
      continue;
    }
    INFO("Found position is " + to_string(pos.value()));

    result = testObj.input->get_block(pos.value(), item.size());
    if (!result.has_value()) {
      // auto testval = to_string(result.value().size());
      FAIL("ERROR: Could not read from found position");
      continue;
    }

    if (result.value().size() != item.size()) {
      FAIL("ERROR: Read block size mismatch. Expected: " +
           to_string(item.size()) +
           ", got: " + to_string(result.value().size()));
      continue;
    }

    std::string resultString{
        std::string{result.value().begin(), result.value().end()}};
    INFO("String at found location is " + resultString);
    if (resultString != item) {
      FAIL("ERROR: Strings don't match. Expected: " + item +
           ", got: " + resultString);
    }
    CHECK(resultString == item);
  }
}

TEST_CASE("Serialize test", "[bencodeElem][bencodeElemMember]") {
  CHECK(serialize_test(bencodeElem("boba"), string("4:boba")));
  CHECK(serialize_test(bencodeElem(123), string("i123e")));
  CHECK(serialize_test(bencodeElem(112323), string("i112323e")));
  CHECK(serialize_test(bencodeElem(0), string("i0e")));
  CHECK(serialize_test(
      bencodeElem(
          bencodeDict{{string("announce"), bencodeElem("babaika")},
                      {string("info"),
                       bencodeList{bencodeElem(1337), bencodeElem("chepuha")}},
                      {string("test"), bencodeElem(123)}}),
      string("d") + string("8:announce7:babaika") +
          string("4:infoli1337e7:chepuhae") + string("4:testi123e") +
          string("e")));
  CHECK(serialize_test(
      bencodeElem(
          bencodeList{bencodeElem(123), bencodeElem("test_string"),
                      bencodeElem(bencodeDict{
                          {string("aboba"), bencodeElem(123)},
                          {string("shershavchik"), bencodeElem("chto?")}})}),
      string("li123e11:test_stringd5:abobai123e12:shershavchik5:chto?ee")));
}
TEST_CASE("calculateStringSize test", "[bencodeElem][bencodeElemMember]") {
  CHECK(calculateStringSize_test(
      bencodeElem{bencodeDict{{string{"proverka"}, bencodeElem{1234}}}}, 18));
  CHECK(calculateStringSize_test(bencodeElem{bencodeList{bencodeDict{
                                     {string{"proverka"}, bencodeElem{1234}}}}},
                                 20));
  bencodeDict dict = bencodeDict{
      {string("announce"), bencodeElem("babaika")},
      {string("info"), bencodeList{bencodeElem(1337), bencodeElem("chepuha")}},
      {string("test"), bencodeElem(123)}};
  CHECK(calculateStringSize_test(bencodeElem(123), 5));
  CHECK(calculateStringSize_test(bencodeElem("boba"), 6));
  CHECK(calculateStringSize_test(bencodeElem(dict), 55));
  CHECK(calculateStringSize_test(
      bencodeElem{
          bencodeList{bencodeElem{123}, bencodeElem{string{"proverka"}}}},
      17));
  CHECK(calculateStringSize_test(
      bencodeElem(
          bencodeList{bencodeElem(123), bencodeElem("test_string"),
                      bencodeElem(bencodeDict{
                          {string("aboba"), bencodeElem(123)},
                          {string("shershavchik"), bencodeElem("chto?")}})}),
      57));
}
TEST_CASE("Deserialize test", "[bencodeElem][nonMember]") {
  CHECK_FALSE(deserialize_simple("").has_value());
  CHECK(deserialize_test(string{"0:"}, bencodeElem{string{""}}));
  CHECK(deserialize_test(string{"0:asd"}, bencodeElem{string{""}}));
  bencodeElem myelem1{bencodeList{}};
  CHECK(deserialize_test(string{"le"}, myelem1));
  CHECK(deserialize_test(string{"de"}, bencodeElem{bencodeDict{}}));
  CHECK_FALSE(deserialize_test(string{"1234:asd"}, bencodeElem{string{""}}));
  CHECK_FALSE(deserialize_test(string{"1:asd"}, bencodeElem{string{""}}));
  CHECK_FALSE(deserialize_test(string{"1:asd0:asd"}, bencodeElem{string{""}}));

  CHECK(deserialize_test(string{"i1234e"}, bencodeElem{int{1234}}));
  CHECK(
      deserialize_test(string{"8:proverka"}, bencodeElem{string("proverka")}));

  bencodeElem comp{
      bencodeList{bencodeElem{1234}, bencodeElem{string{"proverka"}}}};
  CHECK(deserialize_test(string{"li1234e8:proverkae"}, comp));
  CHECK(deserialize_test(string{"li1234e8:proverkaeeeee"}, comp));

  CHECK(deserialize_test(
      string{"li1234el8:proverkai123ee4:jopae"},
      bencodeElem{
          bencodeList{bencodeElem{1234},
                      bencodeElem{bencodeList{bencodeElem{string{"proverka"}},
                                              bencodeElem{123}}},
                      bencodeElem(string{"jopa"})}}));
  CHECK(deserialize_test(
      string{"d8:proverkai1234ee"},
      bencodeElem{bencodeDict{{string{"proverka"}, bencodeElem{1234}}}}));
  CHECK(deserialize_test(
      string("li123e11:test_stringd5:abobai123e12:shershavchik5:chto?ee"),
      bencodeElem(
          bencodeList{bencodeElem(123), bencodeElem("test_string"),
                      bencodeElem(bencodeDict{
                          {string("aboba"), bencodeElem(123)},
                          {string("shershavchik"), bencodeElem("chto?")}})})));

  CHECK_FALSE(deserialize_test(std::string{"l2:ab3:abc4:chtoe"}, comp));
  CHECK_THROWS(deserialize_test(
      string("li123e11:qwesda12312test_stringd5:abobai123e12:shershavchik5:"
             "chto?ee"),
      bencodeElem(
          bencodeList{bencodeElem(123), bencodeElem("test_string"),
                      bencodeElem(bencodeDict{
                          {string("aboba"), bencodeElem(123)},
                          {string("shershavchik"), bencodeElem("chto?")}})})));
}

TEST_CASE_METHOD(iparserTests, "get_torrent_test", "[parser][member]") {
  auto result = testObj.get_torrent(TorrentFiletype::lazy);
  REQUIRE(result != nullptr);
}
TEST_CASE("GetPair_test", "[parser][nonmember]") {
  vector<string> true_vals{
      string{"8:announcei1234e"},
      string{"7:stringsl5:hello5:worldee"},
      string{"4:datad4:name5:Alice3:agei25ee"},
      string{"6:nestedd6:level1d6:level2i99eee"},
      string{"5:emptyde"},
  };

  vector<string> false_vals{
      string{""},
      string{"8:announce"},
  };

  for (const auto &val : true_vals) {
    INFO(string{"Current argument is \""} + val + "\"");
    std::optional<std::pair<std::string, bencodeElem>> result;
    try {
      result = get_bencode_pair(val);
    } catch (const exception &ex) {
      FAIL(ex.what());
    }
    CHECK(result.has_value());
  }
  INFO("true_vals successful");
  for (const auto &val : false_vals) {
    INFO(string{"Current argument is \""} + val + "\"");
    std::optional<std::pair<std::string, bencodeElem>> result;
    try {
      result = get_bencode_pair(val);
    } catch (const exception &ex) {
      FAIL(ex.what());
    }
    CHECK_FALSE(result.has_value());
  }
}
