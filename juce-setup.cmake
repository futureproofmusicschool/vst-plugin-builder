# juce-setup.cmake
#
# Every plugin's CMakeLists.txt includes this file. It does two things:
#
# 1. Finds JUCE.
#    - If the repo has a JUCE folder with JUCE inside it (a git clone with
#      submodules), that copy is used.
#    - Otherwise (for example a "Download ZIP" copy, where the JUCE folder is
#      missing or empty), the pinned JUCE version below is downloaded once,
#      about 23 MB, into build/juce-<version>/ at the repo root. Every plugin
#      shares that one download. Delete that folder to force a fresh download.
#
# 2. Decides whether a build copies the plugin into the plugin folders.
#    - Mac: yes by default, into ~/Library/Audio/Plug-Ins (no admin rights
#      needed). Turn it off with -DPLUGIN_AUTO_INSTALL=OFF.
#    - Windows and Linux: no. The Windows VST3 folder
#      (C:\Program Files\Common Files\VST3) needs administrator rights, so a
#      build that tried to copy there would fail for a normal user. Copy the
#      .vst3 from the build folder by hand instead.
#
# The JUCE pin here must match the JUCE git submodule. If you move the
# submodule, update all three values below (the hash is the SHA-256 of the
# archive at the URL).

include_guard(GLOBAL)

set(VPB_JUCE_VERSION "8.0.12")
set(VPB_JUCE_COMMIT  "501c07674e1ad693085a7e7c398f205c2677f5da")
set(VPB_JUCE_SHA256  "7aa768568c3949545ffcc31ebd1c2be36f3ea7757662e1d014f7355378f3c6e4")

set(VPB_ROOT "${CMAKE_CURRENT_LIST_DIR}")

# Auto-install switch
if(APPLE)
    set(_vpb_auto_install_default ON)
else()
    set(_vpb_auto_install_default OFF)
endif()
option(PLUGIN_AUTO_INSTALL
       "Copy the built plugin into this computer's plugin folders (Mac default ON, elsewhere OFF)"
       ${_vpb_auto_install_default})

# JUCE
if(EXISTS "${VPB_ROOT}/JUCE/CMakeLists.txt")
    message(STATUS "Using JUCE from ${VPB_ROOT}/JUCE")
    add_subdirectory("${VPB_ROOT}/JUCE" "${CMAKE_BINARY_DIR}/JUCE")
else()
    set(_vpb_juce_dir "${VPB_ROOT}/build/juce-${VPB_JUCE_VERSION}")

    # A lock, so two plugins configuring at the same time don't both download.
    file(MAKE_DIRECTORY "${VPB_ROOT}/build")
    file(LOCK "${VPB_ROOT}/build/juce-download.lock" GUARD PROCESS TIMEOUT 900)

    include(FetchContent)
    if(EXISTS "${_vpb_juce_dir}/CMakeLists.txt")
        message(STATUS "Using downloaded JUCE ${VPB_JUCE_VERSION} from ${_vpb_juce_dir}")
        set(FETCHCONTENT_SOURCE_DIR_JUCE "${_vpb_juce_dir}")
    else()
        message(STATUS "No JUCE folder found. Downloading JUCE ${VPB_JUCE_VERSION} (about 23 MB, one time only)...")
        # This plugin's build folder may remember an earlier download that has
        # since been deleted. Forget it, so the download really happens again.
        if(FETCHCONTENT_BASE_DIR)
            file(REMOVE_RECURSE "${FETCHCONTENT_BASE_DIR}/juce-subbuild")
        else()
            file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/_deps/juce-subbuild")
        endif()
    endif()

    FetchContent_Declare(JUCE
        URL        "https://github.com/juce-framework/JUCE/archive/${VPB_JUCE_COMMIT}.tar.gz"
        URL_HASH   "SHA256=${VPB_JUCE_SHA256}"
        SOURCE_DIR "${_vpb_juce_dir}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(JUCE)

    if(NOT EXISTS "${_vpb_juce_dir}/CMakeLists.txt")
        message(FATAL_ERROR
            "JUCE could not be set up in ${_vpb_juce_dir}. Check the internet "
            "connection, delete that folder and this plugin's build folder, then try again.")
    endif()

    file(LOCK "${VPB_ROOT}/build/juce-download.lock" RELEASE)
endif()
