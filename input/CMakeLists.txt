add_library(InputProvider STATIC
  ControllerInputProvider.cpp
)

target_include_directories(InputProvider PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(InputProvider PUBLIC MappingCore PRIVATE ${REMAPPER_SDL_TARGET})