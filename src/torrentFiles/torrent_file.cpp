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
  if (!fileChecksResult.has_value()) {
    throw runtime_error("File format checks failed " + path.string());
  }

  auto filedata = reader->get_whole_file();
  if (!filedata.has_value() || filedata->size() != reader->gcount()) {
    throw runtime_error("Failed to read file " + path.string());
  }

  auto deserFile = deserialize(string(filedata->begin(), filedata->end()));
  if (deserFile.has_value() ||
      deserFile->getStoredTypeAsKey() == bencodeKeySymbols::mapstart) {
    return get<bencodeDict>(*deserFile.value().data);
  }
  throw runtime_error("");
}

torrentFile::torrentFile(std::filesystem::path path) : data(buildData(path)) {
  _file_path = path;
}

torrentFile::torrentFile(const torrentFile &param)
    : data(param.data), _file_path(param.file_path()),
      _announce(param._announce), _amountOfUrls(param._amountOfUrls) {}
