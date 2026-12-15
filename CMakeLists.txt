cmake_minimum_required(VERSION 3.25)

# Edit and Continue dla MSVC, jeśli jest obsługiwane.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project(ControllerRemapper LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
  add_compile_options(/utf-8 /W4)
endif()

# --- Zależności (pobierane automatycznie podczas konfiguracji CMake) ---
include(FetchContent)

set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(nlohmann_json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)

# SDL3 - odczyt kontrolerów. Linkowany statycznie, żeby nie kopiować SDL3.dll obok exe.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
  URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.2.20.zip)

FetchContent_MakeAvailable(nlohmann_json googletest SDL3)

set(REMAPPER_SDL_TARGET SDL3::SDL3-static)

# ViGEmClient - biblioteka do wirtualnego kontrolera (tylko Windows).
# Przypięta do konkretnego commita, bo projekt jest już zarchiwizowany.
if (WIN32)
  FetchContent_Declare(ViGEmClient
    URL https://github.com/nefarius/ViGEmClient/archive/b66d02d57e32cc8595369c53418b843e958649b4.zip)
  FetchContent_MakeAvailable(ViGEmClient)
endif()

enable_testing()

add_subdirectory(core)
add_subdirectory(tests)
add_subdirectory(input)

if (WIN32)
  add_subdirectory(integration)
  add_subdirectory(apps/VirtualPadTest)
endif()

add_subdirectory(apps/GameInputBridge)
# Controller Mapper wymaga Qt 6. Bez Qt reszta projektu nadal się buduje.
find_package(Qt6 QUIET COMPONENTS Widgets)
if (Qt6_FOUND)
  add_subdirectory(apps/ControllerMapper)
else()
  message(WARNING "Qt 6 nie został znaleziony - Controller Mapper nie będzie budowany. "
                  "Ustaw CMAKE_PREFIX_PATH na katalog Qt, np. C:/Qt/6.8.1/msvc2022_64")
endif()