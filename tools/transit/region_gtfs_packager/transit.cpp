#include <boost/algorithm/string.hpp>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <ostream>

#include <zip.h>
#include <curl/curl.h>
#include <zipconf.h>

#include "transit.hpp"
#include "gtfs_export.hpp"

namespace comaps::transit::region_gtfs
{
std::ostream* m_log = nullptr;

std::string m_data_version = {};
static bool m_verbose = false;
std::string m_output_dir = "out";
std::string m_data_dir = "../../../data";

int SetVerbose(bool verbose)
{
  m_verbose = verbose;
  return 0;
}

int SetOutputDir(std::string outputDir)
{
  if (outputDir.empty())
  {
    std::cerr << "Output dir empty." << std::endl;
    return 1;
  }
  
  while (!outputDir.empty() && outputDir.back() == '/')
    outputDir.pop_back();

  m_output_dir = std::move(outputDir);

  if (m_verbose)
    std::cout << "Output dir set: " << m_output_dir << std::endl;

  return 0;
}

int SetDataDir(std::string dataDir)
{
  if (dataDir.empty())
  {
    std::cerr << "Data dir empty." << std::endl;
    return 1;
  }

  while (!dataDir.empty() && dataDir.back() == '/')
    dataDir.pop_back();

  m_data_dir = std::move(dataDir);

  if (m_verbose)
    std::cout << "Data dir set: " << m_data_dir << std::endl;

  return 0;
}

std::string DataRegionDir() { return m_data_dir + "/transit/regions"; }
std::string BordersDir()    { return m_data_dir + "/borders"; }

std::string CacheDir() { return m_output_dir + "/cache"; }
std::string RegionFeedDir() { return CacheDir() + "/region_feed"; }
std::string ZipOutDir() { return m_output_dir + "/zip"; }
std::string FeedCacheDir() { return CacheDir() + "/feed"; }

struct ScopedTimer
{
  using Clock = std::chrono::steady_clock;

  std::string label;
  Clock::time_point start = Clock::now();

  explicit ScopedTimer(std::string l) : label(std::move(l)) {}

  ~ScopedTimer()
  {
    auto const end = Clock::now();
    auto const ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    if (m_log) *m_log << "[timing] " << label << ": " << ms << " ms\n";
  }
};

bool ParseKeyValueLine(std::string line, std::string &key, std::string &value)
{
  boost::trim(line);
  if (line.empty() || line.front() == '#')
    return false;

  auto const pos = line.find('=');
  if (pos == std::string::npos)
    return false;

  key = line.substr(0, pos);
  value = line.substr(pos + 1);

  boost::trim(key);
  boost::trim(value);
  return !key.empty();
}

static int ReadRegionDir(std::vector<RegionDefinition> *regionDefinitions)
{
  // Find files to read
  for (const auto & entry : fs::directory_iterator(DataRegionDir()))
  {
    if (entry.is_regular_file() && entry.path().extension() == ".region")
    {
      std::cerr << "Region found: " << entry.path().filename() << std::endl;
      // Parse region file
      RegionDefinition region = {};

      std::fstream RegionFile(entry.path());
      if (!RegionFile.is_open())
        continue;

      std::string line;
      while (std::getline(RegionFile, line))
      {
        std::string key;
        std::string val;
        if (!ParseKeyValueLine(line, key, val))
          continue;

        if (key == "region_id")
          region.region_id = val;
        else if (key == "name")
          region.name = val;
        else if (key == "data_version")
          region.data_version = val;
        else if (key == "api_base")
          region.api_base = val;
        else if (key == "feed")
          region.feedCodes.push_back(FeedCodeFromFeedFilename(val));
      }

      regionDefinitions->push_back(region);
    }
  }

  return 0;
}

int ExtractFeedDir(std::string const &feedFilename)
{
  auto const feedCode = FeedCodeFromFeedFilename(feedFilename);
  auto const cacheFeedDir = fs::path(CacheDir()) / "feed";
  auto const zipPath = cacheFeedDir / feedFilename;
  auto const outRoot = cacheFeedDir / feedCode;

  zip* archive = zip_open((CacheDir() + "/feed/" + feedFilename).c_str(), 0, NULL);

  if (!archive)
  {
    std::cerr << "Failed opening \"" << CacheDir() << "/feed/" << feedFilename << "\"" << std::endl;
    return 1;
  }

  zip_uint64_t const numFiles = zip_get_num_entries(archive, 0);
  if (numFiles <= 0)
    return 0;

  fs::create_directory(outRoot);

  for (zip_uint64_t i = 0; i < numFiles; ++i)
  {
    struct zip_stat fileInfo;
    zip_stat_init(&fileInfo);

    if (zip_stat_index(archive, i, 0, &fileInfo) != 0)
      continue;

    std::string name = fileInfo.name ? std::string(fileInfo.name) : "";
    if (name.empty() || name.back() == '/')
      continue;

    if (m_log) *m_log << "File name: " << fileInfo.name << std::endl;

    fs::path rel = fs::path(name);
    if (!IsSafeZipRelativePath(rel))
    {
      std::cerr << "Skipping unsafe path in zip: " << name << std::endl;
      continue;
    }

    fs::path outPath = outRoot / rel;
    fs::create_directories(outPath.parent_path());

    if (m_log) *m_log << "Writing: " << outPath.string() << std::endl;

    zip_file *file = zip_fopen_index(archive, i, 0);
    if (!file)
      continue;

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open())
    {
      zip_fclose(file);
      std::cerr << "Failed to open output file: " << outPath.string() << std::endl;
      continue;
    }

    char buffer[8192];
    zip_int64_t n = 0;
    while ((n = zip_fread(file, buffer, sizeof(buffer))) > 0)
      out.write(buffer, static_cast<std::streamsize>(n));
    
    if (n < 0)
      std::cerr << "zip_fread error for: " << fileInfo.name << "\n";

    zip_fclose(file);
  }

  zip_close(archive);

  return 0;
}

int DownloadGtfsFeed(std::string const &api_base, std::string const &feedFilename)
{
  std::string base = api_base;
  std::string ua = "CoMaps-Transit-Packager/0.1 (+https://www.comaps.app)";
  if (!base.empty() && base.back() != '/')
    base.push_back('/');

  std::string url = base + feedFilename;

  fs::path outDir = fs::path(CacheDir()) / "feed";
  fs::create_directories(outDir);
  fs::path outPath = outDir / feedFilename;
  fs::path tmpPath = outDir / (feedFilename + ".part");

  std::error_code ec;
  if (fs::exists(outPath, ec) && fs::file_size(outPath, ec) > 0)
  {
    if (m_log) *m_log << "Cache hit: " << outPath << std::endl;
    return 0;
  }

  CURL *curl = curl_easy_init();
  if (!curl)
  {
    std::cerr << "curl_easy_init failed" << std::endl;
    return 1;
  }

  FILE *fp = fopen(tmpPath.string().c_str(), "wb");
  if (!fp)
  {
    std::cerr << "Failed to open output file: " << tmpPath.string() << std::endl;
    curl_easy_cleanup(curl);
    return 1;
  }

  curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl, CURLOPT_USERAGENT, ua.c_str());
  curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteToFile);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);

  curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
  curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

  curl_easy_setopt(curl, CURLOPT_TIMEOUT, 0L);
  curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L);
  curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);   

  CURLcode res = curl_easy_perform(curl);

  long httpCode = 0;
  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

  fclose(fp);
  curl_easy_cleanup(curl);

  if (res != CURLE_OK)
  {
    std::cerr << "Download failed (" << httpCode << "): " << curl_easy_strerror(res) << std::endl;
    fs::remove(tmpPath, ec);
    return 1;
  }

  fs::rename(tmpPath, outPath, ec);
  if (ec)
  {
    std::cerr << "Failed to rename " << tmpPath.string() << " -> " << outPath.string() << ": " << ec.message() << std::endl;
    fs::remove(tmpPath, ec);
    return 1;
  }

  std::cout << "Downloaded " << url << " -> " << outPath.string() << std::endl;
  return 0;
}

int ValidateFeed(gtfs::Feed const &feed, std::string const &feedCode)
{
  if (feedCode.empty())
  {
    std::cerr << "ValidateFeed: missing feedCode" << std::endl;  
    return 1;
  }

  auto const & info = feed.get_feed_info();
  if (info.feed_publisher_name.empty() || info.feed_publisher_url.empty())
  {
    // Required for copyright notice.
    std::cerr << "Feed " << feedCode << ": missing required publisher name || url." << std::endl;
    return 1;
  }

  if (feed.get_stops().empty())
  {
    std::cerr << "Feed " << feedCode << ": stops.txt is empty or missing." << std::endl;
    return 1;
  }

  if (feed.get_stop_times().empty())
  {
    std::cerr << "Feed " << feedCode << ": stop_times.txt is empty or missing." << std::endl;
    return 1;
  }

  if (feed.get_trips().empty())
  {
    std::cerr << "Feed " << feedCode << ": trips.txt is empty or missing." << std::endl;
    return 1;
  }

  if (feed.get_routes().empty())
  {
    std::cerr << "Feed " << feedCode << ": routes.txt is empty or missing." << std::endl;
    return 1;
  }

  if (feed.get_calendar().empty() && feed.get_calendar_dates().empty())
  {
    std::cerr << "Feed " << feedCode << ": no calendar.txt or calendar_dates.txt (service availability may be incomplete)." << std::endl;
  }

  return 0;
}

int ZipDirectory(fs::path const &inputDir, fs::path const &outZipPath)
{
  if (!fs::exists(inputDir) || !fs::is_directory(inputDir))
  {
    std::cerr << "ZipDirectory: inputDir is not a directory: " << inputDir.string() << std::endl;
    return 1;
  }

  std::error_code ec;
  fs::create_directories(outZipPath.parent_path(), ec);
  if (ec)
  {
    std::cerr << "ZipDirectory: failed to create output dir: " << outZipPath.parent_path().string() << " (" << ec.message() << ")" << std::endl;
    return 1;
  }

  int err = 0;
  zip *za = zip_open(outZipPath.string().c_str(), ZIP_CREATE | ZIP_TRUNCATE, &err);
  if (!za)
  {
    std::cerr << "ZipDirectory: zip_open failed for " << outZipPath.string() << " (err=" << err << ")" << std::endl;
    return 1;
  }

  for (auto const &entry : fs::recursive_directory_iterator(inputDir))
  {
    if (!entry.is_regular_file())
      continue;

    fs::path filePath = entry.path();

    fs::path relPath = fs::relative(filePath, inputDir, ec);
    if (ec)
    {
      std::cerr << "ZipDirectory: relative() failed for " << filePath.string() << " (" << ec.message() << ")" << std::endl;
      zip_close(za);
      return 1;
    }
    std::string zipName = relPath.generic_string();

    zip_source *src = zip_source_file(za, filePath.string().c_str(), 0, 0);
    if (!src)
    {
      std::cerr << "ZipDirectory: zip_source_file failed for " << filePath.string() << std::endl;
      zip_close(za);
      return 1;
    }

    zip_int64_t idx = zip_file_add(za, zipName.c_str(), src, ZIP_FL_OVERWRITE);
    if (idx < 0)
    {
      std::cerr << "ZipDirectory: zip_file_add failed for " << zipName << std::endl;
      zip_source_free(src);
      zip_close(za);
      return 1;
    }

    zip_set_file_compression(za, idx, ZIP_CM_DEFLATE, 9);
  }

  if (zip_close(za) != 0)
  {
    std::cerr << "ZipDirectory: zip_close failed for " << outZipPath.string() << std::endl;
    return 1;
  }

  return 0;
}

int Run()
{
  m_log = m_verbose ? &std::cout : nullptr;
  if (m_log) *m_log << "Verbose mode enabled." << std::endl;

  // Init CURL
  curl_global_init(CURL_GLOBAL_DEFAULT);

  // Set data version
  m_data_version = CurrentDateYYMMDD();

  // Read region files
  std::vector<RegionDefinition> regionDefinitions = {};
  if (ReadRegionDir(&regionDefinitions))
  {
    std::cerr << "Error reading region directory.";
    return 1;
  }

  std::cout << "Regions found: " << regionDefinitions.size() << std::endl;

  // Create feed list
  std::vector<std::string> allFeedCodes = {};

  // Check feed existence in /out/cache
  for (RegionDefinition regionDefinition : regionDefinitions) {
    ScopedTimer t("region download/extract total " + regionDefinition.region_id);
    for (std::string feedCode : regionDefinition.feedCodes)
    {
      std::string feedFilename = FeedFilenameFromCode(feedCode);
      ScopedTimer tf("feed download/extract total " + feedCode);
      
      if (std::find(allFeedCodes.begin(), allFeedCodes.end(), feedCode) != allFeedCodes.end())
       continue;

      allFeedCodes.push_back(feedCode);

      if (fs::is_regular_file(fs::path(CacheDir() + "/feed/" + feedFilename)))
      {
        if (m_log) *m_log << "Found local feed " << feedFilename << std::endl;

        if (fs::is_directory(fs::path(CacheDir() + "/feed/" + feedCode)))
        {
          std::cout << "Found local feed directory " << feedCode << std::endl;
          continue;
        }

        {
          ScopedTimer t2("extract " + feedCode);
          ExtractFeedDir(feedFilename);
        }

        continue;
      }

      if (m_log) *m_log << feedFilename << " not found." << std::endl;

      {
        ScopedTimer t3("download " + feedCode);
        DownloadGtfsFeed(regionDefinition.api_base, feedFilename);
      }

      {
        ScopedTimer t4("extract " + feedCode);
        ExtractFeedDir(feedFilename);
      }
    }
  }

  std::cout << "Unique feed IDs: " << allFeedCodes.size() << std::endl;

  // Write region feeds
  for (RegionDefinition regionDefinition : regionDefinitions)
  {
    ScopedTimer t("region total " + regionDefinition.region_id);
    std::cout << "Writing region feed " << regionDefinition.region_id << std::endl;
    
    std::string outRegionDir = RegionFeedDir() + "/" + regionDefinition.region_id;
    fs::path outZipPath = fs::path(ZipOutDir()) / (regionDefinition.region_id + ".gtfs.zip");

    // Poly region
    PolyRegion region;

    {
      ScopedTimer t2("load poly");
      ReadPolyFile(fs::path(BordersDir()) / (regionDefinition.region_id + ".poly"), region);
    }
   
    std::unordered_set<std::string> keptStopIds;
    std::unordered_set<std::string> keptTripIds;
    std::unordered_set<std::string> keptRouteIds;
    std::unordered_set<std::string> keptServiceIds;
    std::unordered_set<std::string> keptShapeIds;

    // Region manifest
    WriteRegionManifest(outRegionDir, m_data_version, regionDefinition.region_id, regionDefinition.name, regionDefinition.api_base, regionDefinition.feedCodes);

    // Region feed
    gtfs::FeedInfo regionFeedInfo = {};
    regionFeedInfo.feed_publisher_name = "CoMaps Transit";
    regionFeedInfo.feed_contact_url = "https://www.comaps.app";
    regionFeedInfo.feed_lang = "en";
    regionFeedInfo.feed_version = "1";

    auto agencies = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_agency, gtfs::write_agency_header);
    auto stops = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_stops, gtfs::write_stops_header);
    auto routes = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_routes, gtfs::write_routes_header);
    auto trips = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_trips, gtfs::write_trips_header);
    auto stop_times = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_stop_times, gtfs::write_stop_times_header);
    auto calendar = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_calendar, gtfs::write_calendar_header);
    auto calendar_dates = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_calendar_dates, gtfs::write_calendar_dates_header);
    auto shapes = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_shapes, gtfs::write_shapes_header);
    auto feed_info = OpenCsvTruncWithHeader(outRegionDir, gtfs::file_feed_info, gtfs::write_feed_info_header);

    WriteRegionFeedInfo(feed_info, regionFeedInfo);

    // Mix feeds
    for (std::string feedCode : regionDefinition.feedCodes)
    {
      ScopedTimer tf("feed total " + feedCode);

      if (feedCode.empty())
        continue;

      gtfs::Feed feed = gtfs::Feed(CacheDir() + "/feed/" + feedCode);
      {
        ScopedTimer t5("read_feed " + feedCode);

        gtfs::Result res = feed.read_feed();
        if (res.code != gtfs::ResultCode::OK)
        {
          std::cerr << "Failed to read feed " << feedCode << std::endl;
          continue;
        }
      }
    
      if (ValidateFeed(feed, feedCode))
      {
        std::cerr << "Validation failed for " << feedCode << std::endl;
        continue;
      }

      if (m_log) *m_log << "Validation for " << feedCode << " successful; prefixing now." << std::endl;

      std::string prefix = feedCode;

      {
        ScopedTimer t6("filter+write " + feedCode);
        WriteStops(stops, feed, prefix, region, keptStopIds);
        WriteStopTimes(stop_times, feed, prefix, keptStopIds, keptTripIds);
        WriteTrips(trips, feed, prefix, keptTripIds, keptRouteIds, keptServiceIds, keptShapeIds);
  
        WriteRoutes(routes, feed, prefix, keptRouteIds);
        WriteCalendar(calendar, feed, prefix, keptServiceIds);
        WriteCalendarDates(calendar_dates, feed, prefix, keptServiceIds);
        WriteShapes(shapes, feed, prefix, keptShapeIds);
  
        WriteAgencies(agencies, feed, prefix);
      }
    }

    {
      ScopedTimer t7("zip region output");
      if (ZipDirectory(outRegionDir, outZipPath))
        continue;

      fs::remove_all(outRegionDir);
    }
  }

  curl_global_cleanup();

  std::cout << "Done." << std::endl;
  return 0;
}
} // comaps::transit::region_gtfs

static void PrintUsage(char const *argv0)
{
  std::cout
    << "Usage: " << argv0 << " [--verbose|-v] [--out|-o <dir>]" << std::endl
    << "  -v, --verbose     Enable verbose logging" << std::endl
    << "  -o, --out <dir>   Output directory (default: out)" << std::endl
    << "  -d, --data-dir <dir>  Data directory containing borders/ and transit/ (default: ../../../data)" << std::endl;
}

int main (int argc, char **argv)
{
  using namespace comaps::transit::region_gtfs;

  for (int i = 1; i < argc; ++i)
  {
    std::string arg = argv[i];

    if (arg == "-v" || arg == "--verbose")
    {
      SetVerbose(true);
      continue;
    }

    if (arg == "-o" || arg == "--out")
    {
      if (i + 1 >= argc)
      {
        std::cerr << "Missing value for " << arg << std::endl;
        PrintUsage(argv[0]);
        return 2;
      }
      SetOutputDir(argv[++i]);
      continue;
    }

    if (arg.rfind("--out=", 0) == 0)
    {
      SetOutputDir(arg.substr(std::string("--out=").size()));
      continue;
    }

    if (arg == "-d" || arg == "--data-dir")
    {
      if (i + 1 >= argc)
      {
        std::cerr << "Missing value for " << arg << std::endl;
        PrintUsage(argv[0]);
        return 2;
      }
      SetDataDir(argv[++i]);
      continue;
    }

    if (arg.rfind("--data-dir=", 0) == 0)
    {
      SetDataDir(arg.substr(std::string("--data-dir=").size()));
      continue;
    }

    if (arg == "-h" || arg == "--help")
    {
      PrintUsage(argv[0]);
      return 0;
    }

    std::cerr << "Unknown argument: " << arg << std::endl;
    PrintUsage(argv[0]);
    return 2;
  }

  return Run();
}
