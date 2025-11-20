#pragma once

#include <istream>
#include <unordered_map>

class LocalizedTypesHolder {
public:
  static LocalizedTypesHolder & Instance();
  std::string GetLocalizedTypeName(std::string const & type) const;
  
private:
  using Type2LocalizedType = std::unordered_map<std::string, std::string>;
  Type2LocalizedType m_type2localizedType;
  LocalizedTypesHolder();
  void InitializeMap();
};
