#include <boost/algorithm/string.hpp>
#include <fstream>
#include <sstream>
#include <string>

#include "region_polygon.hpp"

namespace comaps::transit::region_gtfs
{
namespace
{
bool PointOnSegment(double x, double y, double x1, double y1, double x2, double y2)
{
  constexpr double kEps = 1e-6;

  double dx = x2 - x1;
  double dy = y2 - y1;
  double px = x - x1;
  double py = y - y1;

  double len2 = dx * dx + dy * dy;
  if (len2 < kEps * kEps)  // Segment is basically a point.
    return (std::abs(x - x1) < kEps && std::abs(y - y1) < kEps);

  // Collinearity check
  double cross = dx * py - dy * px;
  if (std::abs(cross) > kEps)
    return false;

  // Range check
  double dot = px * dx + py * dy;  // dot < 0 => not on segment.
  if (dot < -kEps)
    return false;
  if (dot > len2 + kEps)
    return false;

  return true;
}

// Ray casting; expects lon/lat in same units as polygon (degrees).
bool PointInRing(double lon, double lat, std::vector<LonLat> const & poly)
{
  if (poly.size() < 3)
    return false;

  bool inside = false;

  // Iterate edges
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
  {
    double xi = poly[i].lon;
    double yi = poly[i].lat;
    double xj = poly[j].lon;
    double yj = poly[j].lat;

    if (PointOnSegment(lon, lat, xi, yi, xj, yj))
      return true;

    bool crosses = ((yi > lat) != (yj > lat)) &&                 // Straddles horizontal line?
                   (lon <                                        // Is to the right?
                    ((xj - xi) * (lat - yi) / (yj - yi) + xi));  // Compute x coordinate.
    if (crosses)
      inside = !inside;
  }
  return inside;
}
}  // namespace

bool ReadPolyFile(std::string const & path, PolyRegion & region)
{
  std::ifstream in(path);
  if (!in.is_open())
    return false;

  std::string line;

  // Ignore name line
  if (!std::getline(in, line))
    return false;

  Poly * currentPoly = nullptr;
  bool inRing = false;
  bool ringIsHole = false;
  Ring ring;

  auto flushRing = [&]()
  {
    if (!inRing || ring.points.empty())
      return;

    if (!ringIsHole)
    {
      region.polys.push_back(Poly{});
      region.polys.back().outer = std::move(ring);
      currentPoly = &region.polys.back();
    }
    else if (currentPoly != nullptr)
    {
      currentPoly->holes.push_back(std::move(ring));
    }

    ring = Ring{};
    inRing = false;
  };

  while (std::getline(in, line))
  {
    boost::trim_left(line);
    if (line.empty())
      continue;

    if (line == "END")
    {
      flushRing();
      continue;
    }

    // Ring ID line, e.g.: "1", "!1"
    if (!inRing)
    {
      ringIsHole = (!line.empty() && line.front() == '!');
      inRing = true;
      ring = Ring{};
      continue;
    }

    // Coordinate line: "<lon> <lat>"
    double lon = 0.0, lat = 0.0;
    std::istringstream ss(line);
    if (ss >> lon >> lat)
    {
      LonLat p{lon, lat};
      ring.points.push_back(p);
      ring.bbox.Add(p);
    }
  }

  flushRing();

  return !region.polys.empty();
}

bool RegionContains(PolyRegion const & region, double lon, double lat)
{
  for (auto const & poly : region.polys)
  {
    if (!poly.outer.bbox.Contains(lon, lat))
      continue;

    if (!PointInRing(lon, lat, poly.outer.points))
      continue;

    bool inHole = false;
    for (auto const & hole : poly.holes)
    {
      if (hole.bbox.Contains(lon, lat) && PointInRing(lon, lat, hole.points))
      {
        inHole = true;
        break;
      }
    }

    if (!inHole)
      return true;
  }
  return false;
}
}  // namespace comaps::transit::region_gtfs
