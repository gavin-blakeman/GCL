# GCL Library CMAKE file

cmake_minimum_required(VERSION 3.24 FATAL_ERROR)

project(GCL LANGUAGES CXX DESCRIPTION "General Class Library")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Options
#   GCL_BUILD_SHARED  Build GCL as a shared library (the default, as before). OFF: a static library.
#   GCL_SQLWRITER     Build the SQL writer (SQLWriter.h / .cpp). Its decimal_t needs Boost.Multiprecision with MPFR
#                     (libmpfr), so it is off by default: GCL has no other dependency outside the C++23 library.
#   GCL_BUILD_TESTS   Build the GoogleTest suite (fetched at configure time). On when GCL is the top-level project.
#   GCL_SCL_DIR       The SCL source directory (GCL uses SCL's header-only bimap and circular_biBuffer). By default
#                     ${CMAKE_SOURCE_DIR}/SCL (the layout of the projects that hold GCL and SCL side by side), else
#                     the directory next to GCL.
option(GCL_BUILD_SHARED "Build GCL as a shared library" ON)
option(GCL_SQLWRITER "Build the SQL writer (needs Boost.Multiprecision and MPFR)" OFF)
option(GCL_BUILD_TESTS "Build the GCL unit tests" ${PROJECT_IS_TOP_LEVEL})

if(EXISTS ${CMAKE_SOURCE_DIR}/SCL/include/bimap.hpp)
  set(GCL_SCL_DEFAULT ${CMAKE_SOURCE_DIR}/SCL)
else()
  set(GCL_SCL_DEFAULT ${CMAKE_CURRENT_SOURCE_DIR}/../SCL)
endif()
set(GCL_SCL_DIR ${GCL_SCL_DEFAULT} CACHE PATH "The SCL source directory")
if(NOT EXISTS ${GCL_SCL_DIR}/include/bimap.hpp)
  message(FATAL_ERROR "GCL: SCL not found at ${GCL_SCL_DIR} (set GCL_SCL_DIR)")
endif()

if(NOT DEFINED SHARED_LIBRARY_DIR)
  set(SHARED_LIBRARY_DIR ${CMAKE_BINARY_DIR})
endif()

set(LIBRARY_OUTPUT_PATH ${CMAKE_BINARY_DIR}/${PROJECT_NAME})

set(SOURCES
	source/base32.cpp
  source/common.cpp
  source/dateTime.cpp
  source/error.cpp
  source/filesystem.cpp
  source/functions.cpp
  source/functionTrace.cpp
  source/resource.cpp
  source/stringFunctions.cpp
  source/translation.cpp
  source/tempFileManager.cpp
  source/alarm/alarmCore.cpp
  source/alarm/alarmDaily.cpp
  source/alarm/alarmWeekly.cpp
  source/dataParser/dataDelimited.cpp
  #source/dataParser/dataLexerXLSX.cpp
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
#  source/parsers/html/htmlParser.cpp
  source/parsers/html/htmlTokeniser.cpp
  source/parsers/html/htmlTokens.cpp
  source/parsers/token.cpp
  source/utf.cpp
  )

set(HEADERS
  GCL
  include/functions.h
  include/any.hpp
  include/common.h
  include/functionTrace.h
  include/crypto/AES.h
  include/dataParser/dataDelimited.h
  include/dataParser/dataLexerXLSX.h
  include/dataParser/dataParserCore.h
  include/dataParser/dataParserHTML.h
  include/dataParser/dataParser_SAPBKG.h
  include/dataParser/dataTables.h
  include/dataParser/ELF/elfCommon.h
  include/dataParser/ELF/elfHeader.h
  include/dataParser/ELF/elfParser.h
  include/dataParser/ELF/programHeader.h
  include/dataParser/ELF/sectionHeader.h
  include/dataParser/intelHEX.h
  include/dateTime.h
  include/config.h
  include/filesystem.h
  include/alarm/alarmCore.h
  include/alarm/alarmDaily.h
  include/alarm/alarmWeekly.h
  include/error.h
  include/logger/loggerManager.h
  include/logger/loggerCore.h
  include/logger/filters/baseFilter.h
  include/logger/filters/debugFilter.h
  include/logger/queues/baseQueue.h
  include/logger/queues/queueQueue.h
  include/logger/records/baseRecord.h
  include/logger/records/debugRecord.h
  include/logger/sinks/baseSink.h
  include/logger/sinks/fileSink.h
  include/logger/sinks/streamSink.h
  include/configurationReader/readerSections.hpp
  include/configurationReader/readerVanilla.hpp
  include/configurationReader/readerCore.hpp
  include/parsers/DOM/DOMNodeAttribute.h
  include/parsers/DOM/DOMNodeBase.h
  include/parsers/DOM/DOMNodeComment.h
  include/parsers/DOM/DOMNodeElement.h
  include/parsers/DOM/DOMNodeText.h
  include/parsers/html/htmlTokeniser.h
  include/parsers/html/htmlParser.h
  include/parsers/html/htmlTokens.h
  include/parsers/lexer.hpp
  include/parsers/token.h
  include/parsers/languageTokens.h
  include/pstring.hpp
  include/resource.h
  include/traits.h
  include/tempFileManager.h
  include/translation.h
  include/utf/utf.h
  )

if(NOT WIN32)                         # the plugin manager uses dlopen (POSIX)
  list(APPEND SOURCES source/pluginManager/pluginManager.cpp)
  list(APPEND HEADERS include/pluginManager/pluginManager.h)
endif()

if(GCL_SQLWRITER)
  find_package(Boost 1.80 REQUIRED)    # Boost.Multiprecision (header only)
  list(APPEND SOURCES source/SQLWriter.cpp)
  list(APPEND HEADERS include/SQLWriter.h include/sqlWriter_typedef.inc include/sqlWriter_variables.inc)
endif()

if(GCL_BUILD_SHARED)
  add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})
else()
  add_library(${PROJECT_NAME} STATIC ${SOURCES} ${HEADERS})
endif()
add_library(GCL::GCL ALIAS ${PROJECT_NAME})
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${GCL_SCL_DIR})

if(GCL_SQLWRITER)
  target_compile_definitions(${PROJECT_NAME} PUBLIC GCL_SQLWRITER)
  target_link_libraries(${PROJECT_NAME} PUBLIC Boost::headers mpfr)
endif()

find_package(Threads REQUIRED)        # the logger's thread
target_link_libraries(${PROJECT_NAME} PUBLIC Threads::Threads ${CMAKE_DL_LIBS})   # dl: the plugin manager

if(GCL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()
