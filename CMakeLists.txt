cmake_minimum_required(VERSION 4.2)
project(horror C)

set(CMAKE_C_STANDARD 11)

include(FetchContent)

set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/.deps")
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

set(RAYLIB_LOCAL_SOURCE_DIR "")

if(EXISTS "${CMAKE_SOURCE_DIR}/.deps/raylib-src/CMakeLists.txt")
    set(RAYLIB_LOCAL_SOURCE_DIR "${CMAKE_SOURCE_DIR}/.deps/raylib-src")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/cmake-build-debug/_deps/raylib-src/CMakeLists.txt")
    set(RAYLIB_LOCAL_SOURCE_DIR "${CMAKE_SOURCE_DIR}/cmake-build-debug/_deps/raylib-src")
endif()

if(RAYLIB_LOCAL_SOURCE_DIR)
    FetchContent_Declare(
            raylib
            SOURCE_DIR "${RAYLIB_LOCAL_SOURCE_DIR}"
    )
else()
    FetchContent_Declare(
            raylib
            GIT_REPOSITORY https://github.com/raysan5/raylib.git
            GIT_TAG 5.5
    )
endif()

FetchContent_MakeAvailable(raylib)

add_executable(horror src/main.c
        src/game.c
        src/game.h
        src/game_state.c
        src/game_state.h
        src/hud.c
        src/hud.h
        src/level/level.c
        src/level/level.h)
target_link_libraries(horror PRIVATE raylib)


#add_custom_command(TARGET horror POST_BUILD
#        COMMAND ${CMAKE_COMMAND} -E copy_directory
#        "${CMAKE_SOURCE_DIR}/assets"
#        "$<TARGET_FILE_DIR:horror>/assets"
#
#        COMMAND ${CMAKE_COMMAND} -E tar
#        "cf" "$<TARGET_FILE_DIR:horror>/$<TARGET_NAME:horror>.zip"
#        --format=zip
#        "$<TARGET_FILE_NAME:horror>"
#        "assets"
#
#        WORKING_DIRECTORY "$<TARGET_FILE_DIR:horror>"
#        COMMENT "Packing $<TARGET_NAME:horror>.zip"
#)
