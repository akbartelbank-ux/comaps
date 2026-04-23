#pragma once
#include <cstdint>
#include "coding/serdes_binary_header.hpp"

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
    visitor(m_featureIdsOffset, "featureIdsOffset");
    visitor(m_reviewsOffset, "reviewsOffset");
    visitor(m_reviewIndexOffset, "reviewIndexOffset");
    visitor(m_stringsOffset, "stringsOffset");
    visitor(m_eosOffset, "eosOffset");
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

  uint64_t m_featureIdsOffset = 0;
  uint64_t m_reviewsOffset = 0;
  uint64_t m_reviewIndexOffset = 0;
  uint64_t m_stringsOffset = 0;
  uint64_t m_eosOffset = 0;  // End of section.
};

template <typename Sink>
void Serialize(Sink & sink);
}  // namespace reviews
