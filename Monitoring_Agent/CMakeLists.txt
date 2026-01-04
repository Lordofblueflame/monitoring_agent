#chatgpt: cmake configuration for Monitoring_Agent project
cmake_minimum_required(VERSION 3.16)
project(Monitoring_Agent LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# ---------- Dependencies ----------
FetchContent_Declare(
  httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.15.3
)

FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)

FetchContent_Declare(
  spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG v1.13.0
)

FetchContent_MakeAvailable(httplib json spdlog)

# cpp-httplib is header-only; if the repo does not provide a CMake target, create one.
if (NOT TARGET httplib)
    add_library(httplib INTERFACE)
    target_include_directories(httplib INTERFACE ${httplib_SOURCE_DIR})
endif()

# ---------- Executable ----------
add_executable(Monitoring_Agent 
 "Source/main.cpp" 
)

target_include_directories(Monitoring_Agent PRIVATE Include)

target_link_libraries(Monitoring_Agent
    PRIVATE
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        httplib
)

target_compile_features(Monitoring_Agent PRIVATE cxx_std_17)

