add_executable(MappingCoreTests
  MappingEngineTests.cpp
  ProfileValidatorTests.cpp
  ProfileManagerTests.cpp
)
target_link_libraries(MappingCoreTests PRIVATE MappingCore GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(MappingCoreTests)