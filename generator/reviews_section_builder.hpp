#pragma once

#include <string>
#include "3party/ankerl/unordered_dense.h"
#include "boost/container/flat_map.hpp"

// TODO: move to a shared library
namespace reviews
{

using rating_t = uint8_t;

/*! A review of a feature. */
struct Review
{
  /*! in the range 0..100 */
  rating_t rating;
  /*! can be in any language */
  std::string opinion;
  /*! the author name as provided by the source system */
  std::string author;
  /*! when the latest version of the review was published */
  time_t date;
};

/*! All reviews of a feature. */
struct FeatureReviews
{
  /*! in the range 0..100 */
  rating_t average_rating;
  /*! ordered by date, newest first */
  std::vector<Review> reviews;
};

using FeatureId = u_int32_t;

}  // namespace reviews

namespace generator
{

/// the interface in this namespace is exposed for testing
namespace reviews
{
DECLARE_EXCEPTION(ParseError, RootException);

using OsmIdToFeatureIdMap = ankerl::unordered_dense::map<base::GeoObjectId, ::reviews::FeatureId>;
using FeatureReviewsMap = boost::container::flat_map<::reviews::FeatureId, ::reviews::FeatureReviews>;

void ParseReviews(json_t * json, OsmIdToFeatureIdMap const & osmIdToFeatureId, FeatureReviewsMap & featureToReviews);

}  // namespace reviews

/*!
 * \brief Write a reviews section to the specfied MWM file.
 * \param reviewsFile a path to reviews JSON file output by the reviews preprocessing tool
 * \param mwmFile a path to the MWM file being updated
 */
void BuildReviewsSection(std::string const & reviewsFile, std::string const & mwmFile);
}  // namespace generator
