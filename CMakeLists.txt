cmake_minimum_required(VERSION 3.12)

project(gtkha C CXX)

# options, set to TRUE or FALSE
# - x11 vs wayland
set(USE_X11 FALSE)
set(USE_WAYFIRE TRUE) # WayfireScreenSaverModule uses this, SwayIdleScreenSaverModule does not
# - mpd vs mpv media player (mpd needs a server, mpv can just play from mounts and supports video)
set(USE_MPD FALSE)
set(USE_MPV TRUE)
# - sound device control
set(USE_ALSA TRUE)
# - embedded browser flavours
set(USE_WEBKIT TRUE) # suggested: gtk's webkit is _relatively_ lightweight. see WebViewUILayoutNode.cpp header comment for notes
set(USE_CEF TRUE) # chrome embedded framework: hefty, i've pretty much abandoned this
# legacy: force full yaml parser, instead of my hacky one
set(USE_YAML_CPP FALSE)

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
SET_FILES(src "${SOURCE_DIR}")

# libs
# follow comment convention of "HASHapt: package name"
find_package(PkgConfig REQUIRED)
#apt: core requirements
pkg_check_modules(PLAP REQUIRED 
	                 #apt: build-essentials (likely installed by default)
	gtk+-3.0         #apt: libgtk-3-dev
	libcurl          #apt: libcurl4-openssl-dev
)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

macro(DEFINE_MODULE SWITCH NAME PATH PACKAGES)
	# several globals defined in here to reduce madness
	if (${${SWITCH}})
		message("building with ${SWITCH}")
		message("- adding files from ${PATH}")
		message("- adding packages ${${PACKAGES}}")
		pkg_check_modules(${NAME} REQUIRED ${${PACKAGES}})
		list(APPEND PLAP_LIBRARIES    ${${NAME}_LIBRARIES})
		list(APPEND PLAP_INCLUDE_DIRS ${${NAME}_INCLUDE_DIRS})
		list(APPEND PLAP_CFLAGS_OTHER ${${NAME}_CFLAGS_OTHER})
		SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -D${SWITCH}")
	elseif( NOT ${PATH} STREQUAL "")
		SET_FILES(modules_files "${PATH}")
		list(REMOVE_ITEM src ${modules_files})
	endif()
endmacro()

#apt: USE_MPD requirements
set(MPD_PACKAGES 
	libmpdclient     #apt: libmpdclient-dev
)
DEFINE_MODULE(USE_MPD MPD "${SOURCE_DIR}/Modules/Media/Impl/MPD" MPD_PACKAGES)

#apt: USE_ALSA requirements
set(ALSA_PACKAGES 
	alsa             #apt: libasound2-dev
)
DEFINE_MODULE(USE_ALSA ALSA "${SOURCE_DIR}/Modules/Alsa" ALSA_PACKAGES)

#apt: USE_X11 requirements
set(X11_PACKAGES 
	x11
	xscrnsaver       #apt: libxss-dev
	xext
)
DEFINE_MODULE(USE_X11 X11 "${SOURCE_DIR}/Modules/ScreenSaver/X11" X11_PACKAGES)

#apt: USE_WAYLAND requirements
set(WAYLAND_PACKAGES
	wayland-client   #apt: libwayland-dev
)
DEFINE_MODULE(USE_WAYFIRE WAYLAND "${SOURCE_DIR}/Modules/ScreenSaver/Wayfire" WAYLAND_PACKAGES)

#apt: USE_YAML_CPP requirements (note: disabling this is probably preferable, will use my 'nyaml' code instead)
SET(YAML_PACKAGES
	yaml-cpp         #apt: libyaml-cpp-dev
)
DEFINE_MODULE(USE_YAML_CPP YAML "" YAML_PACKAGES)

#apt: USE_MPV requirements
set(MPV_PACKAGES
	mpv              #apt: libmpv-dev
)
DEFINE_MODULE(USE_MPV MPV "${SOURCE_DIR}/Modules/Media/Impl/MPVPlayer" MPV_PACKAGES)

#apt: USE_WEBKIT requirements (most web audio needs gstreamer1.0-fdkaac "The GStreamer FDK AAC plugin is missing")
set(WEBKIT_PACKAGES
	webkit2gtk-4.1   #apt: libwebkit2gtk-4.1-dev (optional: gstreamer1.0-fdkaac)
)
DEFINE_MODULE(USE_WEBKIT WEBKIT "${SOURCE_DIR}/Modules/Browser/WebKit" WEBKIT_PACKAGES)

# Chrome Embedded Framework
set(CEF_PACKAGES
)
DEFINE_MODULE(USE_CEF CEF "${SOURCE_DIR}/Modules/Browser/CEF" CEF_PACKAGES)


#message("src:${src}")
add_executable(gtkha ${src})

# params
target_link_libraries(gtkha ${PLAP_LIBRARIES})
target_include_directories(gtkha PUBLIC ${SOURCE_DIR} ${PLAP_INCLUDE_DIRS})
target_compile_options(gtkha PUBLIC ${PLAP_CFLAGS_OTHER} $<$<COMPILE_LANGUAGE:CXX>:-Wno-multichar -Wno-invalid-offsetof>)
