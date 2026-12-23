# GCL tests: GoogleTest (the installed copy if there is one, otherwise fetched), no other dependency.

cmake_minimum_required(VERSION 3.24 FATAL_ERROR)

PROJECT(GCL_tests)

SET(CMAKE_CXX_STANDARD 23)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)

SET(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/test)

include(FetchContent)
find_package(GTest QUIET)
if(NOT GTest_FOUND)
  FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

function(make_includable input_file output_file)
    file(READ ${input_file} content)
    set(delim "for_c++_include")
    set(content "R\"${delim}(\n${content})${delim}\"")
    file(WRITE ${output_file} "${content}")
endfunction(make_includable)

#MAKE_INCLUDABLE(${PROJECT_SOURCE_DIR}/testFiles/testPage.html ${PROJECT_SOURCE_DIR}/generated/testPage.cpp)


set(SOURCES
  main.cpp  
#  parsers/html/test_htmlAttributes.cpp
#  parsers/html/test_htmlBuffer.cpp
#  parsers/html/test_htmlParser.cpp
#  parsers/html/test_htmlTokens.cpp
#  parsers/html/test_htmlTokeniser.cpp  
  test_any.cpp
  test_base32.cpp
  test_dateTime.cpp
  test_error.cpp
  test_filesystem.cpp
  test_functions.cpp
  test_readerSections.cpp
  test_stringFunctions.cpp
  test_translation.cpp
  utf/test_codePoint.cpp
  utf/test_utf.cpp
  utf/test_utfString.cpp
  )

if(GCL_SQLWRITER)
  list(APPEND SOURCES test_sqlWriter.cpp)
endif()

set(LIBRARIES
  GCL
  GTest::gtest
  )

LINK_DIRECTORIES(${CMAKE_BINARY_DIR})

add_executable(${PROJECT_NAME} ${SOURCES})
TARGET_LINK_LIBRARIES(${PROJECT_NAME} ${LIBRARIES})
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

execute_process(COMMAND ${CMAKE_COMMAND} -E
  copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/testFiles/testPage.html ${CMAKE_BINARY_DIR}/testFiles)

ENABLE_TESTING()
include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME})

add_custom_command(TARGET ${PROJECT_NAME} COMMENT "Run tests" POST_BUILD  COMMAND ${PROJECT_NAME})
