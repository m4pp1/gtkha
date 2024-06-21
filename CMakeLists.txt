cmake_minimum_required(VERSION 3.12)

project(gtkha C CXX)

# libs (apt packages in comments, if not in a reasonable default set)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PLAP REQUIRED 
	gtk+-3.0     # libgtk-3-dev
	libcurl      # libcurl4-openssl-dev
	alsa         # libasound2-dev
	libmpdclient # libmpdclient-dev
	x11
	xscrnsaver   # libxss-dev
	xext
	#yaml-cpp # libyaml-cpp-dev
	wayland-client   # libwayland-dev
)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

# source
set(SOURCE_DIR "src")
file(GLOB_RECURSE src CONFIGURE_DEPENDS 
	"${SOURCE_DIR}/*.h" 
	"${SOURCE_DIR}/*.cpp" 
	"${SOURCE_DIR}/*.c"
)
add_executable(gtkha ${src})

# params
target_link_libraries(gtkha ${PLAP_LIBRARIES})
target_include_directories(gtkha PUBLIC ${SOURCE_DIR} ${PLAP_INCLUDE_DIRS})
target_compile_options(gtkha PUBLIC ${PLAP_CFLAGS_OTHER})
