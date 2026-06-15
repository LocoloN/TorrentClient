#include <fstream>
#include <parser/readers/DataReader.hpp>

using namespace std;
using namespace TorrentClient;

bool DataReader::open_file(const std::filesystem::path &path) noexcept {
  if (!filesystem::exists(path)) {
    input.close();
    input.clear();
    used_file_path = "";
    return false;
  }
  input.clear();
  input.open(path, std::ios_base::binary);
  used_file_path = path;

  if (!input.is_open()) {
    input.close();
    input.clear();
    used_file_path = "";
    return false;
  }
  return true;
}

optional<unsigned char>
DataReader::operator[](const streampos &index) const noexcept {
  if (!is_good())
    return nullopt;
  if (index < 0)
    return nullopt;

  input.seekg(index);
  if (!input.good())
    return nullopt;

  int ch = input.peek();
  if (ch == EOF || !input.good())
    return nullopt;

  return static_cast<unsigned char>(ch);
}

DataReader &DataReader::operator=(DataReader &&param) noexcept {
  input = std::move(param.input);
  used_file_path = param.used_file_path;
  return *this;
}

optional<vector<unsigned char>>
DataReader::get_block(streampos offset, size_t size) const noexcept {
  input.clear();
  if (offset >= filesystem::file_size(used_file_path)) {
    return nullopt;
  }

  input.seekg(offset);
  optional<vector<unsigned char>> result{vector<unsigned char>(size)};
  input.read(reinterpret_cast<char *>(result.value().data()),
             static_cast<long long>(size));

  if (input.fail() || input.gcount() < result.value().size()) {
    result.value().resize(input.gcount());
  }
  if (result.value().size() <= 0) {
    return nullopt;
  }
  return result;
}

void DataReader::close_file() noexcept {
  input.clear();
  input.close();
  used_file_path = "";
}

DataReader::DataReader(DataReader &&param) noexcept
    : input(std::move(param.input)) {
  used_file_path = param.used_file_path;
}

inline streamsize DataReader::gcount() const noexcept { return input.gcount(); }
