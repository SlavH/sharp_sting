cmake_minimum_required(VERSION 3.20)
project(sharp_sting VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(libpqxx REQUIRED)
find_package(spdlog REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(NETTLE REQUIRED IMPORTED_TARGET nettle)

include(FetchContent)

FetchContent_Declare(
  cpp_httplib
  URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.18.1.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cpp_httplib)

FetchContent_Declare(
  nlohmann_json
  URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(sharp_sting
  src/main.cpp
  src/config.cpp
  src/database.cpp
  src/handlers/auth.cpp
  include/bcrypt/bcrypt.cpp
)

target_include_directories(sharp_sting PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${cpp_httplib_SOURCE_DIR}
  ${nlohmann_json_SOURCE_DIR}/single_include
)

target_link_libraries(sharp_sting PRIVATE
  libpqxx::pqxx
  spdlog::spdlog
  PkgConfig::NETTLE
  bcrypt
  wsock32
  ws2_32
)
