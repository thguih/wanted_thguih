cmake_minimum_required(VERSION 3.16)

# Mac : un seul programme pour Intel et Apple, des macOS 11 (a regler avant project)
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()
if(NOT CMAKE_OSX_ARCHITECTURES)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

project(avis_de_recherche C)
set(CMAKE_C_STANDARD 99)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# raylib est telecharge et compile en statique : rien a installer pour jouer.
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
if(WIN32)
  # OpenGL 2.1 : accepte par bien plus de cartes graphiques (et par Wine) que 3.3
  set(OPENGL_VERSION "2.1" CACHE STRING "" FORCE)
endif()
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
FetchContent_MakeAvailable(raylib)

add_executable(avis_de_recherche src/main.c)
target_link_libraries(avis_de_recherche PRIVATE raylib)

# Le lanceur est cree a la racine du projet, a cote de Assets/
if(WIN32)
  set(NOM_LANCEUR "Wanted-Windows")
elseif(APPLE)
  set(NOM_LANCEUR "Wanted-Mac")
else()
  set(NOM_LANCEUR "Wanted-Linux")
endif()
set_target_properties(avis_de_recherche PROPERTIES
  OUTPUT_NAME "${NOM_LANCEUR}"
  RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}>")

if(UNIX)
  target_link_libraries(avis_de_recherche PRIVATE m)
endif()
if(MSVC)
  target_compile_options(avis_de_recherche PRIVATE /utf-8)
  target_link_options(avis_de_recherche PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
elseif(MINGW)
  target_link_options(avis_de_recherche PRIVATE -mwindows -static -s)
endif()
if(APPLE)
  target_link_libraries(avis_de_recherche PRIVATE objc)   # plein ecran natif
  # Signature locale (sans compte Apple) des deux architectures
  add_custom_command(TARGET avis_de_recherche POST_BUILD
    COMMAND codesign --force --sign - $<TARGET_FILE:avis_de_recherche>)
endif()
