project(reviews)

set(SRC
  model.hpp
  serdes.hpp
  serdes.cpp
)

omim_add_library(${PROJECT_NAME} ${SRC})

target_link_libraries(${PROJECT_NAME}
  coding
)

#omim_add_test_subdirectory(descriptions_tests)
