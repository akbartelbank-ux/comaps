#pragma once
#include <filesystem>
#include <string>

#include "../../../3party/just_gtfs/just_gtfs.h"
#include "region_polygon.hpp"

namespace comaps::transit::region_gtfs
{
namespace fs = std::filesystem;

void WriteAgencies(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix);
void WriteStops(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix, PolyRegion const & region, std::unordered_set<std::string> &keptStopIds);
void WriteRoutes(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix, std::unordered_set<std::string> &keptRouteIds);
void WriteTrips(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                std::unordered_set<std::string> const &keptTripIds,
                std::unordered_set<std::string> &keptRouteIds,
                std::unordered_set<std::string> &keptServiceIds,
                std::unordered_set<std::string> &keptShapeIds);
void WriteStopTimes(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                    std::unordered_set<std::string> const &keptStopIds, std::unordered_set<std::string> &keptTripIds);
void WriteCalendar(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix, 
                   std::unordered_set<std::string> const &keptServiceIds);
void WriteCalendarDates(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                        std::unordered_set<std::string> const &keptServiceIds);
void WriteShapes(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                 std::unordered_set<std::string> const &keptShapeIds);

void WriteRegionFeedInfo(std::ofstream &out, gtfs::FeedInfo const &info);

int WriteRegionManifest(fs::path const &outDir, std::string const &dataVersion, std::string const &regionId, std::string const &regionName, 
                        std::string const &apiBase, std::vector<std::string> const &feedCodes);


std::string UtcNowIso8601();
std::string JsonEscape(std::string s);

template <typename HeaderFn>
std::ofstream OpenCsvTruncWithHeader(fs::path const &outDir, std::string const &filename, HeaderFn &&writeHeader)
{
  fs::create_directories(outDir);
  std::ofstream out((outDir / filename).string(), std::ios::binary | std::ios::trunc);
  if (!out.is_open())
    throw std::runtime_error("Failed to open " + (outDir / filename).string());

  writeHeader(out);
  return out;
}


inline std::string PrefixId(std::string const &prefix, std::string const &id)
{
  if (id.empty())
    return {};
  return prefix + ":" + id;
}

inline std::string JoinUrl(std::string base, std::string const &path)
{
  if (!base.empty() && base.back() != '/')
    base.push_back('/');
  return base + path;
}

}  // namespace comaps::transit::region_gtfs
