#include <cstdio>
#include <iostream>
#include <ostream>
#include <boost/algorithm/string.hpp>
#include <zip.h>
#include <curl/curl.h>

#include "transit.hpp"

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
std::string ZipOutDir() { return CacheDir() + "/zip"; }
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

int Run()
{
  m_log = m_verbose ? &std::cout : nullptr;
  if (m_log) *m_log << "Verbose mode enabled." << std::endl;

  // Init CURL
  curl_global_init(CURL_GLOBAL_DEFAULT);

  // Set data version
  m_data_version = CurrentDateYYMMDD();

  // Read region files

  // Create feed list
 
  // Check feed existence in /out/cache
  
  // Write region feeds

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
