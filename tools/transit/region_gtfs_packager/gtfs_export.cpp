#include <cstdio>
#include <vector>
#include <fstream>
#include <string>

#include "gtfs_export.hpp"

namespace comaps::transit::region_gtfs
{
// Writers
void WriteAgencies(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix)
{
  for (auto const &agency : feed.get_agencies())
  {
    std::vector<std::string> fields{
      gtfs::wrap(PrefixId(prefix, agency.agency_id)),
      gtfs::wrap(agency.agency_name),
      gtfs::wrap(agency.agency_url),
      agency.agency_timezone,
      agency.agency_lang,
      gtfs::wrap(agency.agency_phone),
      agency.agency_fare_url,
      agency.agency_email
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteStops(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix, PolyRegion const &region, std::unordered_set<std::string> &keptStopIds)
{
  for (auto const &stop : feed.get_stops())
  {
    if (!stop.coordinates_present)
      continue;

    if (!RegionContains(region, stop.stop_lon, stop.stop_lat))
      continue;

    std::string stopId = PrefixId(prefix, stop.stop_id);
    keptStopIds.insert(stopId);

    std::vector<std::string> fields{
      gtfs::wrap(stopId),
      gtfs::wrap(stop.stop_code),
      gtfs::wrap(stop.stop_name),
      gtfs::wrap(stop.stop_desc),
      gtfs::wrap(stop.stop_lat),
      gtfs::wrap(stop.stop_lon),
      gtfs::wrap(PrefixId(prefix, stop.zone_id)),
      stop.stop_url,
      gtfs::wrap(stop.location_type),
      gtfs::wrap(PrefixId(prefix, stop.parent_station)),
      stop.stop_timezone,
      gtfs::wrap(stop.wheelchair_boarding),
      gtfs::wrap(PrefixId(prefix, stop.level_id)),
      gtfs::wrap(stop.platform_code)
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteRoutes(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix, std::unordered_set<std::string> &keptRouteIds)
{
  for (auto const & route : feed.get_routes())
  {
    std::string routeId = PrefixId(prefix, route.route_id);

    if (keptRouteIds.find(routeId) == keptRouteIds.end())
      continue;

    std::vector<std::string> fields{
      gtfs::wrap(routeId),
      gtfs::wrap(PrefixId(prefix, route.agency_id)),
      gtfs::wrap(route.route_short_name),
      gtfs::wrap(route.route_long_name),
      gtfs::wrap(route.route_desc),
      gtfs::wrap(route.route_type),
      route.route_url,
      route.route_color,
      route.route_text_color,
      gtfs::wrap(route.route_sort_order),
      "" /* continuous_pickup */,
      "" /* continuous_drop_off */
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteTrips(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                std::unordered_set<std::string> const &keptTripIds,
                std::unordered_set<std::string> &keptRouteIds,
                std::unordered_set<std::string> &keptServiceIds,
                std::unordered_set<std::string> &keptShapeIds)
{
  for (auto const & trip : feed.get_trips())
  {
    std::string tripId = PrefixId(prefix, trip.trip_id);
    if (keptTripIds.find(tripId) == keptTripIds.end())
      continue;

    std::string routeId = PrefixId(prefix, trip.route_id);
    std::string serviceId = PrefixId(prefix, trip.service_id);
    std::string shapeId = PrefixId(prefix, trip.shape_id);

    keptRouteIds.insert(routeId);
    keptServiceIds.insert(serviceId);
    if (!shapeId.empty())
      keptShapeIds.insert(shapeId);

    std::vector<std::string> fields{
      gtfs::wrap(routeId),
      gtfs::wrap(serviceId),
      gtfs::wrap(tripId),
      gtfs::wrap(trip.trip_headsign),
      gtfs::wrap(trip.trip_short_name),
      gtfs::wrap(trip.direction_id),
      gtfs::wrap(PrefixId(prefix, trip.block_id)),
      gtfs::wrap(shapeId),
      gtfs::wrap(trip.wheelchair_accessible),
      gtfs::wrap(trip.bikes_allowed)
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteStopTimes(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                    std::unordered_set<std::string> const &keptStopIds, std::unordered_set<std::string> &keptTripIds)
{
  for (auto const & st : feed.get_stop_times())
  {
    std::string stopId = PrefixId(prefix, st.stop_id);
    if (keptStopIds.find(stopId) == keptStopIds.end())
      continue;

    std::string tripId = PrefixId(prefix, st.trip_id);
    keptTripIds.insert(tripId);

    std::vector<std::string> fields{
      gtfs::wrap(tripId),
      st.arrival_time.get_raw_time(),
      st.departure_time.get_raw_time(),
      gtfs::wrap(PrefixId(prefix, st.stop_id)),
      gtfs::wrap(st.stop_sequence),
      gtfs::wrap(st.stop_headsign),
      gtfs::wrap(st.pickup_type),
      gtfs::wrap(st.drop_off_type),
      "" /* continuous_pickup */,
      "" /* continuous_drop_off */,
      gtfs::wrap(st.shape_dist_traveled),
      gtfs::wrap(st.timepoint)
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteCalendar(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix, 
                   std::unordered_set<std::string> const &keptServiceIds)
{
  for (auto const & item : feed.get_calendar())
  {
    std::string serviceId = PrefixId(prefix, item.service_id);

    if (keptServiceIds.find(serviceId) == keptServiceIds.end())
      continue;

    std::vector<std::string> fields{
      gtfs::wrap(serviceId),
      gtfs::wrap(item.monday),
      gtfs::wrap(item.tuesday),
      gtfs::wrap(item.wednesday),
      gtfs::wrap(item.thursday),
      gtfs::wrap(item.friday),
      gtfs::wrap(item.saturday),
      gtfs::wrap(item.sunday),
      item.start_date.get_raw_date(),
      item.end_date.get_raw_date()
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteCalendarDates(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                        std::unordered_set<std::string> const &keptServiceIds)
{
  for (auto const & d : feed.get_calendar_dates())
  {
    std::string serviceId = PrefixId(prefix, d.service_id);

    if (keptServiceIds.find(serviceId) == keptServiceIds.end())
      continue;

    std::vector<std::string> fields{
      gtfs::wrap(serviceId),
      d.date.get_raw_date(),
      gtfs::wrap(d.exception_type)
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

void WriteShapes(std::ofstream &out, gtfs::Feed const &feed, std::string const &prefix,
                 std::unordered_set<std::string> const &keptShapeIds)
{
  for (auto const & sh : feed.get_shapes())
  {
    std::string shapeId = PrefixId(prefix, sh.shape_id);

    if (keptShapeIds.find(shapeId) == keptShapeIds.end())
      continue;

    std::vector<std::string> fields{
      gtfs::wrap(shapeId),
      gtfs::wrap(sh.shape_pt_lat),
      gtfs::wrap(sh.shape_pt_lon),
      gtfs::wrap(sh.shape_pt_sequence),
      gtfs::wrap(sh.shape_dist_traveled)
    };
    gtfs::write_joined(out, std::move(fields));
  }
}

// Region-level feed_info: write once per region (not per source feed)
void WriteRegionFeedInfo(std::ofstream &out, gtfs::FeedInfo const &info)
{
  std::vector<std::string> fields{
    gtfs::wrap(info.feed_publisher_name),
    info.feed_publisher_url,
    info.feed_lang,
    "" /* default_lang */,
    info.feed_start_date.get_raw_date(),
    info.feed_end_date.get_raw_date(),
    gtfs::wrap(info.feed_version),
    info.feed_contact_email,
    info.feed_contact_url
  };
  gtfs::write_joined(out, std::move(fields));
}

// Region manifest
int WriteRegionManifest(fs::path const &outDir, std::string const &dataVersion, std::string const &regionId, std::string const &regionName, 
                        std::string const &apiBase, std::vector<std::string> const &feedCodes)
{
  fs::create_directories(outDir);
  std::ofstream out((outDir / (regionId + ".manifest.json")).string(), std::ios::binary | std::ios::trunc);
  if (!out.is_open())
    return 1;

  out << "{\n";
  out << "  \"schema_version\": 1,\n";
  out << "  \"data_version\": " << dataVersion << ",\n";
  out << "  \"region_id\": \"" << JsonEscape(regionId) << "\",\n";
  out << "  \"name\": \"" << JsonEscape(regionName) << "\",\n";
  out << "  \"build_time_utc\": \"" << UtcNowIso8601() << "\",\n";
  out << "  \"feeds\": [\n";

  for (size_t i = 0; i < feedCodes.size(); ++i)
  {
    std::string const & code = feedCodes[i];
    std::string url = JoinUrl(apiBase, code + ".gtfs.zip");

    out << "    {\n";
    out << "      \"feed_code\": \"" << JsonEscape(code) << "\",\n";
    out << "      \"source_url\": \"" << JsonEscape(url) << "\"\n";
    out << "    }" << (i + 1 < feedCodes.size() ? "," : "") << "\n";
  }

  out << "  ]\n";
  out << "}\n";

  return 0;
}

std::string UtcNowIso8601()
{
  using clock = std::chrono::system_clock;
  std::time_t t = clock::to_time_t(clock::now());
  std::tm tm{};
#ifdef _WIN32
  gmtime_s(&tm, &t);
#else
  gmtime_r(&t, &tm);
#endif
  char buf[32];
  std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
  return std::string(buf);
}

std::string JsonEscape(std::string s)
{
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s)
  {
    switch (c)
    {
      case '\\': out += "\\\\"; break;
      case '"':  out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:   out += c; break;
    }
  }
  return out;
}
} // comaps::transit::region_gtfs
