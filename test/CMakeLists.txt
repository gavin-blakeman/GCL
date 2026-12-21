# GCL unit tests (GoogleTest, fetched at a pinned version unless a parent project provides it).

include(FetchContent)

if(NOT TARGET GTest::gtest_main)
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        063de7e9578f82b369302001269680b4b1553359  # v1.18.0
    EXCLUDE_FROM_ALL)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

# Not built (as before the GoogleTest conversion): parsers/test_lexer.cpp and parsers/test_token.cpp
# (include/parsers/lexer.hpp needs a missing include/parsers/codePoint.h) and parsers/html/*
# (the HTML parser is not part of the library build).
add_executable(GCL_tests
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
target_link_libraries(GCL_tests PRIVATE GCL::GCL GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(GCL_tests)
