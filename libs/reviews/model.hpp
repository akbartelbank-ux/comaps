#pragma once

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

using FeatureId = uint32_t;

}  // namespace reviews
