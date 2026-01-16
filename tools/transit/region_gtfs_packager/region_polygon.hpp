#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace comaps::transit::region_gtfs
{
struct LonLat
{
  double lon = 0.0;
  double lat = 0.0;
};

struct BBox
{
  double minLon = 0.0;
  double minLat = 0.0;
  double maxLon = -0.0;
  double maxLat = -0.0;
  bool initialized = false;

  void Add(LonLat const & p)
  {
    if (!initialized)
    {
      minLon = maxLon = p.lon;
      minLat = maxLat = p.lat;
      initialized = true;
      return;
    }
    minLon = std::min(minLon, p.lon);
    minLat = std::min(minLat, p.lat);
    maxLon = std::max(maxLon, p.lon);
    maxLat = std::max(maxLat, p.lat);
  }

  bool Contains(double lon, double lat) const
  {
    if (!initialized)
      return false;
    return lon >= minLon && lon <= maxLon && lat >= minLat && lat <= maxLat;
  }
};

struct Ring
{
  std::vector<LonLat> points;
  BBox bbox;
};

struct Poly
{
  Ring outer;
  std::vector<Ring> holes;
};

struct PolyRegion
{
  std::vector<Poly> polys;
};

bool ReadPolyFile(std::string const & path, PolyRegion & region);
bool RegionContains(PolyRegion const & region, double lon, double lat);
}  // namespace comaps::transit::region_gtfs
