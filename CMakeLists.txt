# GCL: General Class Library.
#
# Builds standalone or as a subproject of a larger build. Sibling libraries (SCL) are added
# automatically when they sit next to this directory and no parent project has defined them yet.
# fmt is fetched at a pinned version unless a parent project already provides fmt::fmt.
cmake_minimum_required(VERSION 3.24)

project(GCL LANGUAGES CXX DESCRIPTION "General Class Library")

option(GCL_BUILD_TESTS "Build the GCL unit tests" ${PROJECT_IS_TOP_LEVEL})

include(FetchContent)

if(NOT TARGET fmt::fmt)
  FetchContent_Declare(fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG        208219daff58f2a7438f6931cc2ddc358acf33ef  # 12.2.1
    EXCLUDE_FROM_ALL)
  set(FMT_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(fmt)
endif()

find_package(Boost 1.80 CONFIG REQUIRED COMPONENTS locale filesystem)
find_library(GCL_MPFR_LIBRARY mpfr REQUIRED)
find_library(GCL_GMP_LIBRARY gmp REQUIRED)

add_library(GCL STATIC
  source/base32.cpp
  source/common.cpp
  source/dateTime.cpp
  source/error.cpp
  source/filesystem.cpp
  source/functions.cpp
  source/functionTrace.cpp
  source/resource.cpp
  source/SQLWriter.cpp
  source/stringFunctions.cpp
  source/tempFileManager.cpp
  source/alarm/alarmCore.cpp
  source/alarm/alarmDaily.cpp
  source/alarm/alarmWeekly.cpp
  source/dataParser/dataDelimited.cpp
  source/dataParser/dataParserCore.cpp
  source/dataParser/dataParserHTML.cpp
  source/dataParser/dataParser_SAPBKG.cpp
  source/dataParser/dataTables.cpp
  source/dataParser/ELF/elfHeader.cpp
  source/dataParser/ELF/elfParser.cpp
  source/dataParser/ELF/programHeader.cpp
  source/dataParser/ELF/sectionHeader.cpp
  source/dataParser/intelHEX.cpp
  source/logger/loggerManager.cpp
  source/logger/loggerCore.cpp
  source/logger/filters/baseFilter.cpp
  source/logger/filters/debugFilter.cpp
  source/logger/queues/baseQueue.cpp
  source/logger/queues/queueQueue.cpp
  source/logger/records/baseRecord.cpp
  source/logger/records/debugRecord.cpp
  source/logger/sinks/baseSink.cpp
  source/logger/sinks/fileSink.cpp
  source/logger/sinks/streamSink.cpp
  source/parsers/DOM/DOMNodeAttribute.cpp
  source/parsers/DOM/DOMNodeDocument.cpp
  source/parsers/DOM/DOMNodeBase.cpp
  source/parsers/DOM/DOMNodeElement.cpp
  source/parsers/html/htmlTokeniser.cpp
  source/parsers/html/htmlTokens.cpp
  source/parsers/token.cpp
  source/pluginManager/pluginManager.cpp
  source/utf.cpp
  )
add_library(GCL::GCL ALIAS GCL)

target_compile_features(GCL PUBLIC cxx_std_23)
set_target_properties(GCL PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
target_include_directories(GCL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(GCL
  PUBLIC SCL::SCL fmt::fmt Boost::headers Boost::locale Boost::filesystem
         ${GCL_MPFR_LIBRARY} ${GCL_GMP_LIBRARY})

if(NOT TARGET SCL AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../SCL/CMakeLists.txt)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../SCL ${CMAKE_CURRENT_BINARY_DIR}/SCL)
endif()

if(GCL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()
