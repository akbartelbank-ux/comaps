#pragma once

#include <reviews/model.hpp>

#include <cstdint>

namespace reviews
{

/*! A fractional star rating in the range [1..5] */
using StarRating = float;
constexpr StarRating MIN_STAR_RATING = 1.0;
constexpr StarRating MAX_STAR_RATING = 5.0;

inline StarRating ToStarRating(Rating const rating)
{
  return static_cast<float>(rating) / 25 + 1;
}

}  // namespace reviews
