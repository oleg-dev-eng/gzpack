cmake_minimum_required(VERSION 3.20)
file(STRINGS VERSION APP_VERSION LIMIT_COUNT 1)
project(gzpack VERSION ${APP_VERSION} LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-parameter)

find_package(ZLIB REQUIRED)
find_library(MHD_LIB microhttpd)

add_library(gzcore STATIC src/core.c)
target_include_directories(gzcore PUBLIC src)
target_link_libraries(gzcore PUBLIC ZLIB::ZLIB)

add_executable(gzpack src/main.c)
target_compile_definitions(gzpack PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(gzpack PRIVATE gzcore pthread)
if(MHD_LIB)
    target_link_libraries(gzpack PRIVATE ${MHD_LIB})
endif()

install(TARGETS gzpack RUNTIME DESTINATION bin)
install(FILES packaging/gzpack.conf DESTINATION /etc/gzpack)

include(CTest)
if(BUILD_TESTING)
  add_executable(test_core tests/test_core.c)
  target_link_libraries(test_core PRIVATE gzcore)
  add_test(NAME core COMMAND test_core)
endif()
