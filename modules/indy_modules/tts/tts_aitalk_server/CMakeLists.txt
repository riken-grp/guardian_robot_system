cmake_minimum_required(VERSION 3.2 FATAL_ERROR)
# set the project name and version
project(tts_http_singlebuffer CXX)

# specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find package
find_package(Threads REQUIRED)

file(GLOB dynamic_libraries /opt/AITalk/sdk/aitalk-sdk/lib/libaitalk-sdk-*.so)
foreach (dynamic_library ${dynamic_libraries})
  get_filename_component(dynamic_library_basename "${dynamic_library}" NAME)
  string(REGEX REPLACE "^lib(.*)\\.so$" "\\1" lib "${dynamic_library_basename}")
  list(APPEND aitalk_libs_list ${lib})
endforeach ()
set(aitalk_libs ${aitalk_libs_list})

include_directories(
  include
  /opt/AITalk/sdk/aitalk-sdk/include
)

link_directories(
  /opt/AITalk/sdk/aitalk-sdk/lib/  
)

add_executable(
  tts_aitalk_server
  tts_aitalk_server.cpp
)

# module, library, target link
target_include_directories(tts_aitalk_server PUBLIC "/opt/AITalk/sdk/aitalk-sdk/include")
target_link_libraries(tts_aitalk_server PUBLIC "-pthread" ${aitalk_libs} SDL2 samplerate)
