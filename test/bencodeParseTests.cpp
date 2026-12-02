#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <filesystem>
#include <map>
#include <parser/bencodeElem.hpp>
#include <parser/readers/DataReader.hpp>
#include <string>
#include <variant>
#include "parser/bencodeparse.hpp"

using namespace std;
using namespace TorrentClient;

bencodeElem* fakeSequence;

class iparserTests {
 public:
  unique_ptr<DataReader> testObj;

  iparserTests() : testObj(make_unique<DataReader>()) {}

  const std::filesystem::path txtpath = "../test/testfiles/testfile.txt";
  const std::filesystem::path wrongFormatpath =
      "../test/testfiles/wrongformat.torrent";
  const std::filesystem::path fakeTorrentpath =
      "../test/testfiles/fake.torrent";
  const std::filesystem::path realTorrentpath =
      "../test/testfiles/real.torrent";
  const std::filesystem::path realTorrentpath2 =
      "../test/testfiles/real2.torrent";

  bool fakeTorrentCanBeRead(const std::filesystem::path& torrentPath) {
    testObj->open_file(fakeTorrentpath);
    testObj->is_good();
    return true;
  }
};

bool serialize_test(const bencodeElem& elem, string comp) {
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

bool deserialize_test(const string_view& param,
                      const optional<bencodeElem>& comp) {
  auto opt{deserialize(param)};
  if (!opt.has_value())
    return false;
  auto&& test_elem{opt.value()};
  INFO(string{"deserialized param is " + opt.value().serialize()});

  if (test_elem.getStoredTypeAsKey() != comp->getStoredTypeAsKey()) {
    throw runtime_error{"Type mismatch: expected " +
                        toString(comp->getStoredTypeAsKey()) + " got " +
                        toString(test_elem.getStoredTypeAsKey())};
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
      auto test_val = get_if<int64_t>(test_elem.data.get());
      auto comp_val = get_if<int64_t>(comp->data.get());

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
      auto& test_elem_ref = get<bencodeList>(*test_elem.data);

      if (test_elem.getStoredTypeAsKey() != comp->getStoredTypeAsKey()) {
        FAIL(
            string{"Error in deserialize_test: deserialized stored type is not "
                   "the same as in comp: expected "} +
            toString(comp->getStoredTypeAsKey()) + string{"got"} +
            toString(test_elem.getStoredTypeAsKey()));
      }

      if (test_elem != comp) {
        INFO(string{"wrong deserialization: list"});
        return false;
      }
      size_t i = 0;
      for (auto&& j : get<bencodeList>(*comp->data)) {
        if (test_elem_ref[i] != j)
          FAIL(string{"wrong deserialization: expected "} +
               to_string(get<int64_t>(*comp->data)) + string{" got "} +
               to_string(get<int64_t>(*test_elem.data)));
        i++;
      }
      return true;
    }
    case bencodeKeySymbols::mapstart: {
      auto& test_elem_ref = get<bencodeDict>(*test_elem.data);
      for (const auto& ipair : test_elem_ref) {
        for (const auto& jpair : get<bencodeDict>(*comp->data)) {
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
  testObj->open_file(realTorrentpath);
  INFO("Performing file checks (runFileChecks)");
  REQUIRE_FALSE(runFileChecks(*testObj));
}

TEST_CASE("Get key from bencodeElem variant", "[parser][nonmember]") {

  REQUIRE((bencodeElem(int{123})).getStoredTypeAsKey() ==
          bencodeKeySymbols::intstart);
  REQUIRE((bencodeElem(std::string("test"))).getStoredTypeAsKey() ==
          bencodeKeySymbols::stringstart);
  REQUIRE((bencodeElem(std::vector<bencodeElem>())).getStoredTypeAsKey() ==
          bencodeKeySymbols::liststart);
  REQUIRE((bencodeElem(std::map<std::string, bencodeElem>()))
              .getStoredTypeAsKey() == bencodeKeySymbols::mapstart);
}

TEST_CASE("Get key from char test", "[parser][nonmember]") {
  REQUIRE(getKeyFromChar('i') == bencodeKeySymbols::intstart);
  REQUIRE(getKeyFromChar('l') == bencodeKeySymbols::liststart);
  REQUIRE(getKeyFromChar('d') == bencodeKeySymbols::mapstart);
  REQUIRE(getKeyFromChar('e') == bencodeKeySymbols::end);
  CHECK(getKeyFromChar('0') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('1') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('2') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('3') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('4') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('5') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('6') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('7') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('8') == bencodeKeySymbols::stringstart);
  CHECK(getKeyFromChar('9') == bencodeKeySymbols::stringstart);
}

TEST_CASE_METHOD(iparserTests, "Test files exist", "[nonmember]") {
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

TEST_CASE("Deserialize test", "[bencodeElem][nonmember]") {
  CHECK_FALSE(deserialize("").has_value());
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
  CHECK_FALSE(deserialize_test(
      string("li123e11:qwesda12312test_stringd5:abobai123e12:shershavchik5:"
             "chto?ee"),
      bencodeElem(
          bencodeList{bencodeElem(123), bencodeElem("test_string"),
                      bencodeElem(bencodeDict{
                          {string("aboba"), bencodeElem(123)},
                          {string("shershavchik"), bencodeElem("chto?")}})})));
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

  for (const auto& val : true_vals) {
    INFO(string{"Current argument is \""} + val + "\"");
    std::optional<std::pair<std::string, bencodeElem>> result;
    try {
      result = get_bencode_pair(val);
    } catch (const exception& ex) {
      FAIL(ex.what());
    }
    CHECK(result.has_value());
  }
  INFO("true_vals successful");
  for (const auto& val : false_vals) {
    INFO(string{"Current argument is \""} + val + "\"");
    std::optional<std::pair<std::string, bencodeElem>> result;
    try {
      result = get_bencode_pair(val);
    } catch (const exception& ex) {
      FAIL(ex.what());
    }
    CHECK_FALSE(result.has_value());
  }
}

TEST_CASE("crop_by_markup test", "[parser][nonmember]") {
  auto testVals = GENERATE(
      string{"i123e"}, string{"8:announce"},
      string{"6:nestedd6:level1d6:level2i99eee"},
      string("li123e11:test_stringd5:abobai123e12:shershavchik5:chto?ee"));

  INFO("Executing createBMarkup");
  auto markup = getBMarkup(testVals);
  REQUIRE(markup.has_value());
  INFO(string{"Markup values are {"} + to_string(markup->at(0).first) + "," +
       to_string(markup->at(0).second) + "}");
  auto&& markResult = crop_by_markup(testVals, markup->at(0));
  INFO("Executing deserialize");
  auto deserResult = deserialize(markResult);
  REQUIRE(deserResult);
  REQUIRE(deserResult->serialize() == markResult);
}

TEST_CASE_METHOD(iparserTests, "SearchBDictProp test", "[parser][nonmember]") {
  DataReader reader{realTorrentpath};
  auto rawFile = reader.get_whole_file_as_str();
  REQUIRE(rawFile);
  auto search_param = GENERATE("info", "announce");
  FAIL("NADO DOPISAT TEST");
}

TEST_CASE_METHOD(iparserTests, "getBMarkup_test", "[parser][nonmember]") {
  INFO("Initializing DataReader on " + realTorrentpath2.string());
  DataReader reader{realTorrentpath};
  INFO("Reading file as string in a buffer...");
  auto file = reader.get_whole_file_as_str();
  REQUIRE(file.has_value());
  INFO("Executing getBMarkup on file buffer...");
  auto result_markup = getBMarkup(*file);
  REQUIRE(result_markup);
  INFO("Attempting deserialization on properties...");
  for (const auto& item : *result_markup) {
    INFO(string{"Start symbol '"} + file.value()[item.first] +
         string{"' position is "} + to_string(item.first));
    INFO(string{"End symbol '"} + file.value()[item.second] +
         string{"' position is "} + to_string(item.second));
    auto deser_result =
        deserialize(file->substr(item.first, item.second - item.first + 1));
    REQUIRE(deser_result);
  }
}

TEST_CASE("slice_to_b_view_list test", "[parser][nonmember]") {
  SECTION("Bencode list slicing test") {

    vector<string> test_vals{
        "l", "i123e", "4:info", "d8:proverkai1234ee", "li123e8:proverkae", "e"};
    // collecting strings in one
    string concatenated_test_vals{};
    concatenated_test_vals.reserve(100);
    for (const auto& element : test_vals) {
      concatenated_test_vals.append(element);
    }
    INFO("Concatenated test vals string is " + concatenated_test_vals);
    vector<string_view> expected{test_vals.begin() + 1, test_vals.end() - 1};

    auto markup = getBMarkup(concatenated_test_vals);
    REQUIRE(markup.has_value());
    // slicing concatenated string back
    auto result_slice =
        slice_to_b_view_list(concatenated_test_vals, markup.value());

    REQUIRE(result_slice == expected);
  }
  SECTION("Simple values slicing test") {
    vector<string> test_vals_simple{"i1234e, 4:info, l8:proverkae"};
    for (const auto& item : test_vals_simple) {
      INFO("Test value is " + item);
      markupPair test_val_markup{0, item.length() - 1};
      auto slice_result =
          slice_to_b_view_list(item, vector<markupPair>{test_val_markup});
      REQUIRE(slice_result[0] == item);
    }
  }
  SECTION("Slicing bencoded map to list") {
    FAIL("IMPLEMENT THIS PART");
  }
}

TEST_CASE("get_b_view_map test", "[parser][nonmember]") {
  const auto test_vals = string("d") + string("8:announce7:babaika") +
                         string("4:infoli1337e7:chepuhae") +
                         string("4:testi123e") + string("e");
  string concatenated{};

  FAIL("NOT IMPLEMENTED");
}

TEST_CASE("find_contained_range test", "[parser][nonmember]") {
  vector<markupPair> values{{0, 3},   {1, 2},   {5, 50}, {10, 20},
                            {15, 17}, {21, 25}, {26, 30}};

  CHECK(find_contained_range(values, {0, 0}).size() == 0);
  CHECK(find_contained_range(values, {500, 500}).size() == 0);
  CHECK(find_contained_range(values, 100).size() == 0);
  {
    auto temp = find_contained_range(values, {5, 50});
    auto temp2 = find_contained_range(values, 2);
    CHECK(equal(temp.begin(), temp.end(), values.begin() + 2));
    CHECK(equal(temp2.begin(), temp2.end(), values.begin() + 2));
  }
  CHECK(find_contained_range(values, {0, 3}).size() == 2);
}
