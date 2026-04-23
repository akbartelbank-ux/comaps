#pragma once

#include <cstdint>

#include "coding/serdes_binary_header.hpp"

#include "model.hpp"

namespace reviews
{
enum class Version : uint8_t
{
  V1 = 1,
  Latest = V1
};

struct HeaderV1
{
  template <typename Visitor>
  void Visit(Visitor & visitor)
  {
    visitor(featureIdsOffset, "featureIdsOffset");
    visitor(reviewsOffset, "reviewsOffset");
    visitor(reviewIndexOffset, "reviewIndexOffset");
    visitor(stringsOffset, "stringsOffset");
    visitor(eosOffset, "eosOffset");
  }

  template <typename Sink>
  void Serialize(Sink & sink)
  {
    coding::binary::HeaderSerVisitor<Sink> visitor(sink);
    visitor(*this);
  }

  template <typename Source>
  void Deserialize(Source & source)
  {
    coding::binary::HeaderDesVisitor<Source> visitor(source);
    visitor(*this);
  }

  uint64_t featureIdsOffset = 0;
  uint64_t reviewsOffset = 0;
  uint64_t reviewIndexOffset = 0;
  uint64_t stringsOffset = 0;
  uint64_t eosOffset = 0;  // End of section.
};

/*!
 * \brief Writes the reviews section to MWM file represented by \c sink.
 *
 * Section layout:
 *
 * 1. version: \c uint16
 * 2. header
 *     1. feature ids offset: \c uint64
 *     2. reviews offset: \c uint64
 *     3. review index offset: \c uint64
 *     4. strings offset: \c uint64
 * 3. feature ids: a sorted sequence of \c uint32
 * 4. reviews: a sequence of tuples representing individual reviews, grouped by feature; within
 *    each group ordered by date, descending:
 *     1. rating: \c uint8
 *     2. opinion index: \c varuint - index in strings
 *     3. author index: \c varuint - index in strings
 *     4. date: \c uint16 - number of days since 1970-01-01
 * 5. strings: a BWT-compressed sequence of <code>string</code>s
 *
 * \tparam Sink the type of sink to write to
 * \param[in,out] sink the sink to write to
 * \param[in] featureIds a sorted vector of MWM feature ids
 * \param[in] reviews a vector of \c FeatureReviews, in the order consistent with \c featureIds
 */
template <typename Sink>
void Serialize(Sink & sink, std::vector<FeatureId> const & featureIds, std::vector<FeatureReviews> const & reviews);

}  // namespace reviews
