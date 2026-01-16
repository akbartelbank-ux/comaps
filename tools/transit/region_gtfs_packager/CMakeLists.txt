find_package(PkgConfig REQUIRED)
find_package(CURL REQUIRED)
pkg_check_modules(LIBZIP REQUIRED IMPORTED_TARGET libzip)

add_executable(comaps-transit-packager
  transit.cpp
  gtfs_export.cpp
  region_polygon.cpp
)

target_link_libraries(comaps-transit-packager PRIVATE 
  PkgConfig::LIBZIP
  CURL::libcurl
)
