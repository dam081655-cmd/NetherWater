cmake_minimum_required(VERSION 3.22)
project(nether_water LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
# Also fetches fmt, nlohmann_json, Boost.PFR and magic_enum.
FetchContent_Declare(preloader
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG cc08b40a31471d3e2dedb267f5f17b28da2b0604)
FetchContent_MakeAvailable(preloader)

add_library(nether_water SHARED src/NetherWaterMod.cpp)
target_compile_options(nether_water PRIVATE -Wall -Wextra -fvisibility=hidden)
# nodelete: the game hook must never point into unmapped code.
target_link_options(nether_water PRIVATE -Wl,-z,nodelete -Wl,-z,max-page-size=16384)
target_link_libraries(nether_water PRIVATE
    preloader fmt::fmt nlohmann_json::nlohmann_json Boost::pfr magic_enum::magic_enum log dl)

set(PACKAGE_DIR "${CMAKE_BINARY_DIR}/package")
add_custom_target(levipack ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PACKAGE_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:nether_water>" "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json" "${PACKAGE_DIR}"
    COMMAND ${CMAKE_COMMAND} -E chdir "${PACKAGE_DIR}" ${CMAKE_COMMAND} -E tar cf "${CMAKE_BINARY_DIR}/nether_water.levipack" --format=zip manifest.json libnether_water.so
    DEPENDS nether_water
    VERBATIM)