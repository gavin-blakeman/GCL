# Tests for GCL

CMAKE_MINIMUM_REQUIRED(VERSION 3.16 FATAL_ERROR)

PROJECT(GCL_tests)

SET(CMAKE_CXX_STANDARD 20)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)

SET(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/test)

SET(Boost_USE_STATIC_LIBS ON)
SET(Boost_USE_MULTITHREADED ON)

# The GCL library itself still uses Boost. The tests use GoogleTest.
find_package(Boost CONFIG)
find_package(Boost REQUIRED COMPONENTS locale thread)

include(FetchContent)
FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

function(make_includable input_file output_file)
    file(READ ${input_file} content)
    set(delim "for_c++_include")
    set(content "R\"${delim}(\n${content})${delim}\"")
    file(WRITE ${output_file} "${content}")
endfunction(make_includable)

#MAKE_INCLUDABLE(${PROJECT_SOURCE_DIR}/testFiles/testPage.html ${PROJECT_SOURCE_DIR}/generated/testPage.cpp)

set(DIRECTORIES
  ${CMAKE_SOURCE_DIR}/SCL
  ${Boost_INCLUDE_DIRS}
  ${Boost_INCLUDE_DIRS}
)

set(SOURCES
  main.cpp  
#  parsers/html/test_htmlAttributes.cpp
#  parsers/html/test_htmlBuffer.cpp
#  parsers/html/test_htmlParser.cpp
#  parsers/html/test_htmlTokens.cpp
#  parsers/html/test_htmlTokeniser.cpp  
  test_base32.cpp
  test_dateTime.cpp
  test_error.cpp
  test_filesystem.cpp
  test_functions.cpp
  test_sqlWriter.cpp
  test_stringFunctions.cpp
  utf/test_codePoint.cpp
  utf/test_utf.cpp
  utf/test_utfString.cpp
  )

set(LIBRARIES
  GCL
  fmt
  mpfr
  ${Boost_LIBRARIES}
  GTest::gtest
  )

LINK_DIRECTORIES(${CMAKE_BINARY_DIR})

add_executable(${PROJECT_NAME} ${SOURCES})
TARGET_LINK_LIBRARIES(${PROJECT_NAME} ${LIBRARIES})
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE ${DIRECTORIES})

execute_process(COMMAND ${CMAKE_COMMAND} -E
  copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/testFiles/testPage.html ${CMAKE_BINARY_DIR}/testFiles)

ENABLE_TESTING()
include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME})

add_custom_command(TARGET ${PROJECT_NAME} COMMENT "Run tests" POST_BUILD  COMMAND ${PROJECT_NAME})
