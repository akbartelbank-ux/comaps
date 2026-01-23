#include "routing/speed_camera_prohibition.hpp"

#include "base/string_utils.hpp"

#include <algorithm>
#include <vector>

namespace
{
using CountrySetT = ankerl::unordered_dense::set<std::string_view>;

// List of country names where mwm should be generated without speed cameras.
CountrySetT kSpeedCamerasProhibitedCountries = {
    // both viewing and warning forbidden
    "Bosnia and Herzegovina",
    "Cuba",
    "Czech Republic",
    "Denmark",
    "Egypt",
    "Finland",
    "Germany",
    "Greece",
    "Honduras",
    "India",
    "Ireland",
    "Italy",
    "Jordan",
    "Latvia",
    "Lithuania",
    "Luxembourg",
    "Macedonia",
    "Malaysia",
    "People's Republic of China",
    "Portugal",
    "Singapore",
    "Slovakia",
    "Slovenia",
    "Sweden",
    "Switzerland",
    "Turkey",
    "United Arab Emirates",
    "Vietnam",
    // custom rules, or depends on the state
    "Australia", // depends on state
    "France", // custom rules, exact location prohibited
    "Mexico", // depends on state
    "South Africa", // unclear situation
};

// List of country names where an end user should not be warned about speed cameras during navigation.
CountrySetT kSpeedCamerasPartlyProhibitedCountries = {
    // viewing allowed, warning forbidden
    "Belgium",
};

// List of country names where cameras are fully allowed. For future reference.
CountrySetT kSpeedCamerasFullyAllowedCountries = {
    // both viewing and warning allowed
    "Austria",
    "Brazil",
    "Bulgaria",
    "Canada", // may depends on state
    "Croatia",
    "Hungary",
    "Iceland",
    "Israel",
    "Japan",
    "Kazakhstan",
    "Norway",
    "Pakistan",
    "Philippines",
    "Poland",
    "Romania",
    "Russian Federation",
    "Serbia",
    "Spain",
    "Taiwan",
    "United Kingdom",
    "United States of America",
};


bool IsMwmContained(platform::CountryFile const & mwm, CountrySetT const & countryList)
{
  return std::any_of(countryList.cbegin(), countryList.cend(),
                     [&mwm](auto const & country) { return mwm.GetName().starts_with(country); });
}
}  // namespace

namespace routing
{
bool AreSpeedCamerasProhibited(platform::CountryFile const & mwm)
{
  return IsMwmContained(mwm, kSpeedCamerasProhibitedCountries);
}

bool AreSpeedCamerasPartlyProhibited(platform::CountryFile const & mwm)
{
  return IsMwmContained(mwm, kSpeedCamerasPartlyProhibitedCountries);
}
}  // namespace routing
