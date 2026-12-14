cmake_minimum_required(VERSION 3.20)
project(scotty_upmixer LANGUAGES CXX)

add_library(scotty STATIC
    audio/scotty/scotty_parameters.cpp
    audio/scotty/scotty_stft_upmixer.cpp
    audio/assets_io/apple_asset.cpp)
target_compile_features(scotty PUBLIC cxx_std_20)
target_include_directories(scotty PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/audio")

add_executable(scotty-probe examples/probe.cpp)
target_link_libraries(scotty-probe PRIVATE scotty)

include(CTest)
if(BUILD_TESTING)
    foreach(profile general movie)
        add_test(NAME probe-${profile} COMMAND scotty-probe "${CMAKE_CURRENT_SOURCE_DIR}/assets" ${profile})
    endforeach()
endif()
