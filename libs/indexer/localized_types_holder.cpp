#include "localized_types_holder.hpp"
#include "indexer/search_string_utils.hpp"

#include "coding/reader.hpp"
#include "coding/reader_streambuf.hpp"

#include "base/logging.hpp"

LocalizedTypesHolder::LocalizedTypesHolder(std::unique_ptr<Reader> && reader)
{
  ReaderStreamBuf buffer(std::move(reader));
  std::istream s(&buffer);
  LoadFromStream(s);
}

void LocalizedTypesHolder::LoadFromStream(std::istream & s)
{
  std::string line;
  int lineNumber = 0;
  while (s.good())
  {
    ++lineNumber;
    getline(s, line);
    strings::Trim(line);
    
    // Allow for comments starting with '#' character.
    if (!line.empty() && line[0] == '#')
      continue;
    
    // Skip empty lines.
    if (line.empty())
      continue;

    // Find the '=' separator.
    size_t const pos = line.find('=');
    if (pos == std::string::npos)
    {
      LOG(LWARNING, ("Invalid format in localized types file at line:", lineNumber, "content:", line));
      continue;
    }

    std::string type = line.substr(0, pos);
    std::string localizedType = line.substr(pos + 1);
    
    strings::Trim(type);
    strings::Trim(localizedType);
    
    if (type.empty() || localizedType.empty())
    {
      LOG(LWARNING, ("Empty type or localized type at line:", lineNumber, "content:", line));
      continue;
    }
    
    m_type2localizedType[type] = localizedType;
  }
}

std::string LocalizedTypesHolder::GetLocalizedTypeName(std::string const & type) const
{
  auto key = "type." + type;
  std::replace(key.begin(), key.end(), '-', '.');
  std::replace(key.begin(), key.end(), ':', '_');

  auto const it = m_type2localizedType.find(key);
  return it != m_type2localizedType.end() ? it->second : std::string{};
}
