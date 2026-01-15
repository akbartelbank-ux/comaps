#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <ctime>

namespace comaps::transit::region_gtfs
{
struct RegionDefinition
{
  std::string region_id;
  std::string name;
  std::string data_version;

  std::string api_base;

  std::vector<std::string> feedCodes;
};

inline static std::string CurrentDateYYMMDD()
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
