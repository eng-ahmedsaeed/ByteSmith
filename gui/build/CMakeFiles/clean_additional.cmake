# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "ByteSmithGUI_autogen"
  "CMakeFiles\\ByteSmithGUI_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\ByteSmithGUI_autogen.dir\\ParseCache.txt"
  )
endif()
