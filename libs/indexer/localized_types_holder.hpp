#pragma once

#include <istream>
#include <unordered_map>
#include "coding/reader.hpp"

class LocalizedTypesHolder {

public:
  explicit LocalizedTypesHolder(std::unique_ptr<Reader> && reader);

  /// @return localized type name if found, empty string otherwise.
  std::string GetLocalizedTypeName(std::string const & type) const;

private:
  using Type2LocalizedType = std::unordered_map<std::string, std::string>;
  Type2LocalizedType m_type2localizedType;

  void LoadFromStream(std::istream & s);
};

// Defined in localized_types_holder_loader.cpp.
LocalizedTypesHolder const & GetLocalizedTypes();
