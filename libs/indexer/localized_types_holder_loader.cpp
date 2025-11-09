#include "localized_types_holder.hpp"

#include "platform/platform.hpp"

#include "defines.hpp"

LocalizedTypesHolder const & GetLocalizedTypes()
{
  static LocalizedTypesHolder const instance(GetPlatform().GetReader(LOCALIZED_TYPES_FILE_NAME));
  return instance;
}

