add_library(MappingCore STATIC
  Controller.cpp
  MappingEngine.cpp
  ProfileValidator.cpp
  ProfileManager.cpp
)

# Pozwala pisać #include "core/Controller.hpp" w całym projekcie.
target_include_directories(MappingCore PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(MappingCore PUBLIC nlohmann_json::nlohmann_json)