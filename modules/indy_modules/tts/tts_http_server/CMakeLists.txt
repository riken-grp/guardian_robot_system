cmake_minimum_required(VERSION 3.2 FATAL_ERROR)
# set the project name and version
project(tts_http_server CXX)

# specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find package
find_package(Threads REQUIRED)

include_directories(
  include
  /usr/vt/libtts
)

link_directories(
  /usr/vt/libtts  
)

add_executable(
  tts_http_server
  tts_http_server.cpp
)

# module, library, target link
target_include_directories(tts_http_server PUBLIC "/usr/vt/libtts")
target_link_libraries(tts_http_server PUBLIC "-pthread" ttsapi SDL2 samplerate)
