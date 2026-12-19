cmake_minimum_required(VERSION 3.20)
project(DeepPockets CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # static CRT: nothing to install
add_compile_options(/utf-8 /permissive-)
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
set(VH ${CMAKE_CURRENT_SOURCE_DIR}/third_party/vicehook)
set(KEROSENE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/kerosene)

add_library(deeppockets_core STATIC src/core.cpp src/refill.cpp src/gistub.cpp src/keys.cpp)  # everything that can be tested without the game
target_compile_options(deeppockets_core PRIVATE /W4)
target_include_directories(deeppockets_core PUBLIC src)

set(VH_LIB ${CMAKE_CURRENT_BINARY_DIR}/ViceHook.lib)
add_custom_command(OUTPUT ${VH_LIB}
  COMMAND ${CMAKE_AR} /nologo /machine:x64 /def:${VH}/ViceHook.def /out:${VH_LIB}
  DEPENDS ${VH}/ViceHook.def)
add_custom_target(vicehook_lib DEPENDS ${VH_LIB})

add_library(DeepPockets SHARED src/main.cpp src/db.cpp src/bag.cpp src/act.cpp src/cam.cpp src/ui.cpp src/game.cpp src/hide.cpp src/patch.cpp src/steady.cpp src/mouse.cpp src/art.cpp src/photos.cpp src/padblock.cpp src/gipad.cpp ${KEROSENE}/metaped.cpp)
set_source_files_properties(src/main.cpp src/db.cpp src/bag.cpp src/act.cpp src/cam.cpp src/ui.cpp src/game.cpp src/hide.cpp src/patch.cpp src/steady.cpp src/mouse.cpp src/art.cpp src/photos.cpp src/padblock.cpp src/gipad.cpp PROPERTIES COMPILE_OPTIONS /W4)
set_target_properties(DeepPockets PROPERTIES SUFFIX ".asi")
target_include_directories(DeepPockets PRIVATE ${KEROSENE} ${VH}/inc)
add_dependencies(DeepPockets vicehook_lib)
target_link_libraries(DeepPockets PRIVATE deeppockets_core ${VH_LIB} user32 gdi32 cfgmgr32)

enable_testing()
add_executable(deeppockets_tests tests/test_core.cpp)
target_compile_options(deeppockets_tests PRIVATE /W4)
target_link_libraries(deeppockets_tests PRIVATE deeppockets_core)
add_test(NAME deeppockets_tests COMMAND deeppockets_tests)
