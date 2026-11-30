#include <fstream>
#include <parser/readers/DataReader.hpp>

using namespace std;
using namespace TorrentClient;

DataReader::DataReader(filesystem::path path) {
  open_file(path);
}

bool DataReader::open_file(const std::filesystem::path& path) noexcept {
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

optional<unsigned char> DataReader::operator[](
    const streampos& index) const noexcept {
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

DataReader& DataReader::operator=(DataReader&& param) noexcept {
  input = std::move(param.input);
  used_file_path = param.used_file_path;
  return *this;
}

std::optional<size_t> DataReader::read_into(char* dest, std::size_t size,
                                            streampos offset) const noexcept {
  try {
    input.clear();
    input.seekg(offset);
    if (!input)
      return nullopt;
    input.read(dest, size);
    auto got = input.gcount();
    if (got != size)
      return nullopt;

    return got;
  } catch (const exception& ex) {
    return nullopt;
  }
}

optional<vector<unsigned char>> DataReader::get_block(
    streampos offset, size_t size) const noexcept {
  try {

    input.clear();
    if (offset >= filesystem::file_size(used_file_path)) {
      return nullopt;
    }
    vector<unsigned char> vec(size);
    auto got = read_into(reinterpret_cast<char*>(vec.data()), size, offset);
    if (!got || got != size) {
      return nullopt;
    }
    return vec;
  } catch (const exception& ex) {
    return nullopt;
  }
}

optional<std::string> DataReader::get_block_str(
    streampos offset, std::size_t size) const noexcept {
  input.clear();
  try {
    std::string result_str;
    result_str.resize(size);

    if (offset >= filesystem::file_size(used_file_path)) {
      return nullopt;
    }

    auto got = read_into(result_str.data(), size, offset);
    if (!got || got.value() != size) {
      return nullopt;
    }

    return result_str;

  } catch (const exception& ex) {
    return nullopt;
  }
}

optional<vector<unsigned char>> DataReader::get_whole_file() const noexcept {
  auto file_size = std::filesystem::file_size(UsedFilePath());
  return get_block(0, file_size);
}

optional<std::string> DataReader::get_whole_file_as_str() const noexcept {
  auto file_size = std::filesystem::file_size(UsedFilePath());
  return get_block_str(0, file_size);
}

void DataReader::close_file() noexcept {
  input.clear();
  input.close();
  used_file_path = "";
}

DataReader::DataReader(DataReader&& param) noexcept
    : input(std::move(param.input)) {
  used_file_path = param.used_file_path;
}
