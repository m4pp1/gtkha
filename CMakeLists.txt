cmake_minimum_required(VERSION 3.12)

project(gtkha C CXX)

# libs
find_package(PkgConfig REQUIRED)
pkg_check_modules(PLAP REQUIRED gtk+-3.0 libcurl alsa libmpdclient)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

# source
file(GLOB_RECURSE src CONFIGURE_DEPENDS "src/*.h" "src/*.cpp" "src/*.c")
add_executable(gtkha ${src})

# params
target_link_libraries(gtkha ${PLAP_LIBRARIES})
target_include_directories(gtkha PUBLIC ${PLAP_INCLUDE_DIRS})
target_compile_options(gtkha PUBLIC ${PLAP_CFLAGS_OTHER})
