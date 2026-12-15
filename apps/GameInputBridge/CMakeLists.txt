add_executable(GameInputBridge main.cpp)
target_link_libraries(GameInputBridge PRIVATE MappingCore InputProvider)

if (WIN32)
  target_link_libraries(GameInputBridge PRIVATE VirtualOutput)
  target_compile_definitions(GameInputBridge PRIVATE REMAPPER_HAS_VIRTUAL_OUTPUT=1)
endif()