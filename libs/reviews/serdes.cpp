#include "serdes.hpp"

namespace reviews
{

template <typename Sink>
void Serialize(Sink & sink)
{
  WriteToSink(sink, static_cast<uint8_t>(Version::Latest));
  // TODO
}

}  // namespace reviews
