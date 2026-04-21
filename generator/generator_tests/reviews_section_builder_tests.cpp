#include "base/geo_object_id.hpp"
#include "testing/testing.hpp"

#include "generator/reviews_section_builder.hpp"

namespace generator_tests
{
using namespace generator::reviews;
using namespace ::reviews;
using base::GeoObjectId;

UNIT_TEST(Reviews_ParseJson)
{
  std::string const reviewsJson = R"(
{
  "node/12930342733": {
    "average_rating": 83,
    "reviews": [
      {
        "iat": 1773140318,
        "rating": 90,
        "opinion": "Very good coffee.",
        "author": "reviewer 2"
      },
      {
        "iat": 1773130000,
        "rating": 75,
        "opinion": "Okay coffee",
        "author": "reviewer 1"
      }
    ]
  },
  "way/666": {
    "average_rating": 0,
    "reviews": [
      {
        "iat": 1776666666,
        "rating": 0,
        "opinion": "This element does not exist",
        "author": "tester"
      }
    ]
  }
}
)";
  OsmIdToFeatureIdMap osmIdToFeatureId = {};
  osmIdToFeatureId[GeoObjectId(GeoObjectId::Type::ObsoleteOsmNode, 12930342733)] = 23456;

  Json const root(reviewsJson.c_str());
  FeatureReviewsMap reviewsByFeatureId;
  ParseReviews(root.get(), osmIdToFeatureId, reviewsByFeatureId);

  ASSERT_EQUAL(1, reviewsByFeatureId.size(), ("actual:", reviewsByFeatureId.size()));
  constexpr uint32_t expectedKey = 23456;
  ASSERT(reviewsByFeatureId.contains(expectedKey), ());
  auto const [average_rating, reviews] = reviewsByFeatureId.at(expectedKey);
  ASSERT_EQUAL(83, (uint16_t) average_rating, ());
  ASSERT_EQUAL(2, reviews.size(), ());

  ASSERT_EQUAL(1773140318, reviews[0].date, ());
  ASSERT_EQUAL(90, (uint16_t) reviews[0].rating, ());
  ASSERT_EQUAL("Very good coffee.", reviews[0].opinion, ());
  ASSERT_EQUAL("reviewer 2", reviews[0].author, ());

  ASSERT_EQUAL(1773130000, reviews[1].date, ());
  ASSERT_EQUAL(75, (uint16_t) reviews[1].rating, ());
  ASSERT_EQUAL("Okay coffee", reviews[1].opinion, ());
  ASSERT_EQUAL("reviewer 1", reviews[1].author, ());
}

}  // namespace generator_tests
