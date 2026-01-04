#chatgpt: cmake configuration for Monitoring_Agent project
cmake_minimum_required(VERSION 3.16)
project(Monitoring_Agent LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "ProgramDatabase")
endif()

add_subdirectory("Monitoring_Agent")
