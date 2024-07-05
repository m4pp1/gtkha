cmake_minimum_required(VERSION 3.12)

project(gtkha C CXX)

# options, set to TRUE or FALSE
set(USE_X11 TRUE)
set(USE_WAYLAND TRUE)

macro(SET_FILES ENV PATH)
	# enjoy cmakes syntax
	# - use "macro" not "function" if you want to modify variables
	# - if you pass "src" as ENV, then ${ENV} is "src" and ${${ENV}} is "<the value of src>"
	#message("SET_FILES path: ${PATH}")
	#message("SET_FILES env before: ${${ENV}}")
	file(GLOB_RECURSE ${ENV} CONFIGURE_DEPENDS 
		"${PATH}/*.h" 
		"${PATH}/*.cpp" 
		"${PATH}/*.c"
	)
	#message("SET_FILES env after: ${${ENV}}")
endmacro()

macro(ADD_FILES ENV PATH)
	SET_FILES(new ${PATH})
	list(APPEND ${ENV} ${new})
endmacro()

# source
set(SOURCE_DIR "src")
# add all source
SET_FILES(src "${SOURCE_DIR}")
# remove all modules by default
SET_FILES(modules_files "${SOURCE_DIR}/Modules")
list(REMOVE_ITEM src ${modules_files})
# manually add any 'mandatory' modules
ADD_FILES(src "${SOURCE_DIR}/Modules/SparkFun")
ADD_FILES(src "${SOURCE_DIR}/Modules/MPD")

# libs
# follow comment convention of "HASHapt: package name"
find_package(PkgConfig REQUIRED)
pkg_check_modules(PLAP REQUIRED 
	gtk+-3.0     #apt: libgtk-3-dev
	libcurl      #apt: libcurl4-openssl-dev
	alsa         #apt: libasound2-dev
	libmpdclient #apt: libmpdclient-dev
	#yaml-cpp    #apt: libyaml-cpp-dev
)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

if (USE_X11)
	message("building with USE_X11")
	#apt: X11 requirements
	pkg_check_modules(X11 REQUIRED 
		x11
		xscrnsaver   #apt: libxss-dev
		xext
	)
	ADD_FILES(src "${SOURCE_DIR}/Modules/ScreenSaver/X11")
	list(APPEND PLAP_LIBRARIES    ${X11_LIBRARIES})
	list(APPEND PLAP_INCLUDE_DIRS ${X11_INCLUDE_DIRS})
	list(APPEND PLAP_CFLAGS_OTHER ${X11_CFLAGS_OTHER})
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUSE_X11")
endif()

if (USE_WAYLAND)
	message("building with USE_WAYLAND")
	#apt: wayland requirements
	pkg_check_modules(WAYLAND REQUIRED 
		wayland-client   #apt: libwayland-dev
	)
	ADD_FILES(src "${SOURCE_DIR}/Modules/ScreenSaver/Wayland")
	list(APPEND PLAP_LIBRARIES    ${WAYLAND_LIBRARIES})
	list(APPEND PLAP_INCLUDE_DIRS ${WAYLAND_INCLUDE_DIRS})
	list(APPEND PLAP_CFLAGS_OTHER ${WAYLAND_CFLAGS_OTHER})
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUSE_WAYLAND")
endif()

message("src:${src}")
add_executable(gtkha ${src})

# params
target_link_libraries(gtkha ${PLAP_LIBRARIES})
target_include_directories(gtkha PUBLIC ${SOURCE_DIR} ${PLAP_INCLUDE_DIRS})
target_compile_options(gtkha PUBLIC ${PLAP_CFLAGS_OTHER})
