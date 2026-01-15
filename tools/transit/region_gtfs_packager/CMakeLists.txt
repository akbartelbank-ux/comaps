find_package(PkgConfig REQUIRED)
find_package(CURL REQUIRED)
pkg_check_modules(LIBZIP REQUIRED IMPORTED_TARGET libzip)

target_link_libraries(comaps-transit-packager PRIVATE 
  PkgConfig::LIBZIP
  CURL::libcurl
)
