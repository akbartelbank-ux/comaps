#include "generator/reviews_section_builder.hpp"

#include "base/logging.hpp"
#include "defines.hpp"

namespace generator
{

void BuildReviewsSection(std::string const & reviewsPath, std::string const & mwmFile)
{
  LOG(LINFO, ("Populating", REVIEWS_FILE_TAG, "section from", reviewsPath));
  // TODO: how do we get from a featureId to osm id?
  // TODO
  // collector:   void operator()(FeatureType & ft, uint32_t featureId);
  // feature::ForEachFeature(mwmFile, collector);
  // ...use the collected data in collector to build the section

  LOG(LINFO, ("Section", REVIEWS_FILE_TAG, "is built for", mwmFile));
}
}  // namespace generator
