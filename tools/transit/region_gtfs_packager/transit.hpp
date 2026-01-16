#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <ctime>
#include <filesystem>

#include "../../../3party/just_gtfs/just_gtfs.h"

namespace comaps::transit::region_gtfs
{
namespace fs = std::filesystem;

struct RegionDefinition
{
  std::string region_id;
  std::string name;
  std::string data_version;

  std::string api_base;

  std::vector<std::string> feedCodes;
};

int SetVerbose(bool verbose);
int SetOutputDir(std::string outputDir);

std::string CacheDir();
std::string RegionFeedDir();
std::string DataRegionDir();
std::string ZipOutDir();
std::string FeedCacheDir();

int ExtractFeedDir(std::string const &feedFilename);
int DownloadGtfsFeed(std::string const &api_base, std::string const &feedFilename);
int ValidateFeed(gtfs::Feed const &feed, std::string const &feedCode);
int ZipDirectory(fs::path const &inputDir, fs::path const &outZipPath);

inline bool IsSafeZipRelativePath(fs::path const & p)
{
  if (p.is_absolute())
    return false;

  fs::path norm = p.lexically_normal();
  for (auto const & part : norm)
    if (part == "..")
      return false;

  return true;
}

inline size_t WriteToFile(void *ptr, size_t size, size_t nmemb, void *stream)
{
  FILE *f = static_cast<FILE *>(stream);
  return fwrite(ptr, size, nmemb, f);
}

inline std::string FeedCodeFromFeedFilename(std::string const &feedFilename)
{
  constexpr std::string_view suffix = ".gtfs.zip";
  if (feedFilename.size() >= suffix.size() 
      && feedFilename.compare(feedFilename.size() - suffix.size(), suffix.size(), suffix) == 0)
  {
    return feedFilename.substr(0, feedFilename.size() - suffix.size());
  }
  return feedFilename;
}

inline std::string FeedFilenameFromCode(std::string const &feedCode)
{
  return feedCode + ".gtfs.zip";
}

inline std::string CurrentDateYYMMDD()
{
  using clock = std::chrono::system_clock;
  std::time_t t = clock::to_time_t(clock::now());
  std::tm tm{};
#ifdef _WIN32
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif
  char buf[7];
  std::strftime(buf, sizeof(buf), "%y%m%d", &tm);
  return std::string(buf);
}
} // comaps::transit::region_gtfs
