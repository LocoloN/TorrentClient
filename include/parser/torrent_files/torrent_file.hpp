#pragma once

#include "parser/bencodeElem.hpp"
#include <filesystem>
#include <map>
#include <memory>
#include <parser/readers/DataReader.hpp>
#include <string>
#include <unordered_map>
#include <vector>

class torrentFile_tests;

namespace TorrentClient {

class info {
private:
protected:
  long unsigned int _piece_length = 0;

public:
  info() noexcept = default;
  info(const info &param) noexcept = default;
  info(info &&param) noexcept = default;
  info &operator=(const info &param) noexcept = default;
  info &operator=(info &&param) noexcept = default;
  virtual ~info() = default;
  virtual long unsigned int piece_length() const { return _piece_length; }
  virtual std::string_view pieces() const = 0;
  virtual std::string name() const = 0;
  virtual const std::map<std::filesystem::path, uint64_t> &files() const = 0;
};

class torrentFile {
protected:
  std::unique_ptr<DataReader> reader{nullptr};
  const bencodeDict data;
  unsigned int _amountOfUrls{0};
  std::filesystem::path _file_path;
  mutable std::unordered_map<std::string, const bencodeElem *> shortcuts{};
  friend class ::torrentFile_tests;

private:
  bencodeDict buildData(std::filesystem::path path);

public:
  torrentFile() noexcept = delete;
  torrentFile(std::filesystem::path path);
  torrentFile(const torrentFile &param);
  torrentFile(torrentFile &&param);
  torrentFile &operator=(const torrentFile &param) noexcept = delete;
  torrentFile &operator=(torrentFile &&param) noexcept = delete;

  virtual ~torrentFile() = default;
  // TODO: ДОПИСАТЬ ВСЁ ЧТО НИЖЕ, ЕЩЁ ПОКРЫТЬ ТЕСТАМИ ВЕСЬ КЛАСС
  inline std::filesystem::path file_path() const { return _file_path; };
  std::pair<std::string, bencodeElem> getProperty(std::string_view key);
  std::vector<std::string> announce() const;
  std::string comment() const;
  std::time_t creation_date() const;
  std::optional<std::pair<std::string, const bencodeElem *>>
  find(const std::string &key) const noexcept;
  /**
   * @brief Use this if type of searched value is known
   *
   * @tparam T Type of searched property
   * @param key search key
   * @return pair of a search key and the property you looked for
   */
  template <typename T>
  std::optional<std::pair<std::string, const T *>>
  find(const std::string &key) const noexcept {
    // Type checks
    static_assert(std::is_same_v<T, int> || std::is_same_v<T, std::string> ||
                      std::is_same_v<T, bencodeList> ||
                      std::is_same_v<T, bencodeDict>,
                  "TorrentClient::torrentFile::find() supports only int, "
                  "std::string, bencodeList, bencodeDict");

    // checks if property has already been searched for
    auto hasShortcut = shortcuts.find(key);
    if (hasShortcut != shortcuts.end()) {
      auto temp = get_if<T>(&*hasShortcut->second->data.get());
      if (temp) {
        return make_pair(key, temp);
      }
      return nullopt;
    }

    // main searching
    auto findResult = DFSearchBencode(data, key);
    if (!findResult.second) {
      return nullopt;
    }

    shortcuts[key] = findResult.second;
    auto temp = get_if<T>(shortcuts[key]->data.get());
    if (temp) {
      return make_pair(key, temp);
    }
    return nullopt;
  }
};

} // namespace TorrentClient
