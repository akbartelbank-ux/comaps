#include "localized_types_holder.hpp"
#include "indexer/search_string_utils.hpp"

LocalizedTypesHolder::LocalizedTypesHolder()
{
  InitializeMap();
}

LocalizedTypesHolder & LocalizedTypesHolder::Instance()
{
  static LocalizedTypesHolder instance;
  return instance;
}

std::string LocalizedTypesHolder::GetLocalizedTypeName(std::string const & type) const
{
  auto key = "type." + type;
  std::replace(key.begin(), key.end(), '-', '.');
  std::replace(key.begin(), key.end(), ':', '_');

  auto const it = m_type2localizedType.find(key);
  return it != m_type2localizedType.end() ? it->second : std::string{};
}
