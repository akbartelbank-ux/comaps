#include "serdes.hpp"

#include <cmath>

#include "coding/file_writer.hpp"
#include "coding/text_storage.hpp"
#include "coding/varint.hpp"
#include "coding/write_to_sink.hpp"

namespace reviews
{

template <typename Sink>
void SerializeFeaturesIds(Sink & sink, std::vector<FeatureId> const & featureIds)
{
  for (auto const & featureId : featureIds)
    WriteToSink(sink, featureId);
}

uint16_t EpochDays(time_t const & timestamp)
{
  return floor(static_cast<double>(timestamp) / (24 * 60 * 60));
}

template <typename Sink>
void SerializeFeatureReviews(Sink & sink, uint64_t const startPos, FeatureReviews const & reviews,
                             std::map<std::string, std::uint32_t> const & stringIndex,
                             std::vector<uint32_t> & reviewOffsets)
{
  reviewOffsets.push_back(sink.Pos() - startPos);
  for (Review const & review : reviews.reviews)
  {
    WriteToSink(sink, review.rating);
    WriteVarUint(sink, stringIndex.at(review.opinion));
    WriteVarUint(sink, stringIndex.at(review.author));
    WriteToSink(sink, EpochDays(review.date));
  }
}

template <typename Sink>
void SerializeReviews(Sink & sink, std::vector<FeatureReviews> const & reviews, std::vector<std::string> & strings,
                      std::vector<uint32_t> & reviewOffsets)
{
  // build the string index
  std::map<std::string, std::uint32_t> stringIndex;
  for (FeatureReviews const & fr : reviews)
  {
    for (Review const & r : fr.reviews)
    {
      stringIndex[r.author] = -1;
      stringIndex[r.opinion] = -1;
    }
  }
  for (auto const & s : stringIndex | std::views::keys)
  {
    strings.push_back(s);
    stringIndex[s] = strings.size() - 1;
  }

  auto const startPos = sink.Pos();
  for (FeatureReviews const & fr : reviews)
    SerializeFeatureReviews(sink, startPos, fr, stringIndex, reviewOffsets);
}

template <typename Sink>
void SerializeReviewIndex(Sink & sink, std::vector<FeatureReviews> const & reviews,
                          std::vector<uint32_t> const & reviewOffsets)
{
  CHECK_EQUAL(reviews.size(), reviewOffsets.size(), ());
  for (uint i = 0; i < reviews.size(); i++)
  {
    WriteToSink(sink, reviews[i].average_rating);
    WriteToSink(sink, static_cast<uint16_t>(reviews[i].reviews.size()));
    WriteToSink(sink, reviewOffsets[i]);
  }
}

template <typename Sink>
void SerializeStrings(Sink & sink, std::vector<std::string> const & strings)
{
  coding::BlockedTextStorageWriter<Sink> writer(sink, 200000 /* blockSize */);
  for (auto const & s : strings)
    writer.Append(s);
}

template <typename Sink>
void Serialize(Sink & sink, std::vector<FeatureId> const & featureIds, std::vector<FeatureReviews> const & reviews)
{
  CHECK_EQUAL(featureIds.size(), reviews.size(), ());

  WriteToSink(sink, static_cast<uint8_t>(Version::Latest));

  auto const startPos = sink.Pos();

  HeaderV1 header;
  header.Serialize(sink);

  header.featureIdsOffset = sink.Pos() - startPos;
  SerializeFeaturesIds(sink, featureIds);

  std::vector<std::string> strings;
  std::vector<uint32_t> reviewOffsets;
  header.reviewsOffset = sink.Pos() - startPos;
  SerializeReviews(sink, reviews, strings, reviewOffsets);

  header.reviewIndexOffset = sink.Pos() - startPos;
  SerializeReviewIndex(sink, reviews, reviewOffsets);

  header.stringsOffset = sink.Pos() - startPos;
  SerializeStrings(sink, strings);

  header.eosOffset = sink.Pos() - startPos;
  sink.Seek(startPos);
  header.Serialize(sink);
  sink.Seek(startPos + header.eosOffset);
}

// instantiations required by the generator
template void Serialize(FilesContainerWriter & sink, std::vector<FeatureId> const & featureIds,
                        std::vector<FeatureReviews> const & reviews);

}  // namespace reviews
