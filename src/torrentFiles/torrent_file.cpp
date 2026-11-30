#include <parser/bencodeparse.hpp>
#include <parser/torrent_files/torrent_file.hpp>

using namespace TorrentClient;
using namespace std;

bencodeDict torrentFile::buildData(std::filesystem::path path) {
  reader = make_unique<DataReader>();
  reader->open_file(path);
  if (!reader->is_open()) {
    throw runtime_error("Failed to open file " + path.string());
  }

  auto fileChecksResult = runFileChecks(*reader);
  if (fileChecksResult.has_value()) {
    throw runtime_error("File format checks failed " + path.string() + "\n" +
                        *fileChecksResult);
  }

  auto filedata = reader->get_whole_file();
  if (!filedata.has_value() || filedata->size() != reader->gcount()) {
    throw runtime_error("Failed to read file " + path.string());
  }

  const auto& deserFile =
      deserialize(string(filedata->begin(), filedata->end()));
  if (deserFile.has_value() &&
      deserFile->getStoredTypeAsKey() == bencodeKeySymbols::mapstart) {
    return get<bencodeDict>(*deserFile.value().data);
  }
  throw runtime_error("Could not build data for torrentFile using " +
                      path.string() + "\n could be deserialization error\n");
}

torrentFile::torrentFile(std::filesystem::path path) : data(buildData(path)) {
  _file_path = path;
}

torrentFile::torrentFile(const torrentFile& param)
    : data(param.data),
      _file_path(param.file_path()),
      _amountOfUrls(param._amountOfUrls) {}

/**
 * @brief looks for property
 *
 * @param key searching key, needs to be not in bancode format ,example -
 * "announce"
 * @return pair of string key and pointer to stored value, nullopt if not found
 */
std::optional<std::pair<std::string, const bencodeElem*>> torrentFile::find(
    const std::string& key) const noexcept {

  // checks if property has already been searched for
  auto hasShortcut = shortcuts.find(key);
  if (hasShortcut != shortcuts.end()) {
    return make_pair(key, hasShortcut->second);
  }

  // main searching
  const std::pair<std::string, const bencodeElem*> findResult =
      DFSearchBencode(data, key);
  if (!findResult.second) {
    return nullopt;
  }

  shortcuts[key] = findResult.second;
  return pair<string, const bencodeElem*>{key, shortcuts[key]};
}
