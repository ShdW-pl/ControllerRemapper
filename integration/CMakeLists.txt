add_library(VirtualOutput STATIC
  VirtualControllerOutput.cpp
)

target_include_directories(VirtualOutput PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(VirtualOutput
  PUBLIC MappingCore
  PRIVATE ViGEmClient::ViGEmClient setupapi)