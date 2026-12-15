set(CMAKE_AUTOMOC ON)

add_executable(ControllerMapper
  main.cpp
  MainWindow.cpp
  ProfileEditor.cpp
  ButtonDetector.cpp
)

target_link_libraries(ControllerMapper PRIVATE Qt6::Widgets MappingCore InputProvider)

# Na Windows kopiuje biblioteki Qt obok programu, żeby dało się go uruchomić z Visual Studio.
if (WIN32)
  find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")

  if (WINDEPLOYQT_EXECUTABLE)
    add_custom_command(TARGET ControllerMapper POST_BUILD
      COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations --no-compiler-runtime
              "$<TARGET_FILE:ControllerMapper>"
      COMMENT "Kopiowanie bibliotek Qt (windeployqt)")
  else()
    message(WARNING "Nie znaleziono windeployqt - skopiuj biblioteki Qt obok ControllerMapper.exe ręcznie.")
  endif()
endif()