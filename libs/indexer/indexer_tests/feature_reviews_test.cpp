#include "indexer/feature_utils.hpp"

#include "testing/testing.hpp"

using namespace feature;

UNIT_TEST(Feature_Reviews_StarRatingFormat)
{
  TEST_EQUAL(FormatStarsFractional(1.24f), "★", ());
  TEST_EQUAL(FormatStarsFractional(1.26f), "★⯨", ());
  TEST_EQUAL(FormatStarsFractional(1.74f), "★⯨", ());
  TEST_EQUAL(FormatStarsFractional(1.76f), "★★", ());
}
