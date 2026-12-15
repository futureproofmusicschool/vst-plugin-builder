# juce-setup.cmake
#
# Every plugin's CMakeLists.txt includes this file, right after project().
# It does three things:
#
# 1. Finds JUCE.
#    - If the repo has a JUCE folder with JUCE inside it (a git clone with
#      submodules), that copy is used.
#    - Otherwise (for example a fresh download without Git, where the JUCE
#      folder is missing or empty), the pinned JUCE version below is downloaded
#      once, about 23 MB, into build/juce-<version>/ at the repo root, after
#      checking its SHA-256 fingerprint. Every plugin shares that one copy.
#      Delete that folder to force a fresh download.
#
# 2. Decides whether a build copies the plugin where DAWs look for it.
#    - Mac: into ~/Library/Audio/Plug-Ins/VST3 and .../Components.
#    - Windows: the VST3 into your own user folder,
#      %LOCALAPPDATA%\Programs\Common\VST3 (Steinberg's per-user VST3
#      location), so no administrator rights are needed. JUCE's default,
#      C:\Program Files\Common Files\VST3, needs administrator rights and
#      would make the build fail for a normal user.
#    Turn copying off with -DPLUGIN_AUTO_INSTALL=OFF.
#
# 3. Checks the plugin's identity (codes, names) when configuring, and stops
#    with a plain explanation if something would clash or break. See
#    _vpb_check_identity below.
#
# The JUCE pin here must match the JUCE git submodule. If you move the
# submodule, update all three values below (the hash is the SHA-256 of the
# archive at the URL).

# The identity check runs at the end of each plugin's CMakeLists.txt, after
# juce_add_plugin() has run. It is scheduled before include_guard so that it
# runs for every plugin, even when several are configured together.
cmake_language(DEFER CALL _vpb_check_identity)

include_guard(GLOBAL)

set(VPB_JUCE_VERSION "8.0.18")
set(VPB_JUCE_COMMIT  "e929d107f59a7d14d826236bbe66fcc4ee46fdc8")
set(VPB_JUCE_SHA256  "80de37d536220c7aefa9fc511d4a506dcf2bafc621ee7c0d7410ddd3ac7998db")

set(VPB_ROOT "${CMAKE_CURRENT_LIST_DIR}")

option(PLUGIN_AUTO_INSTALL
       "Copy the built plugin where DAWs look for it (Mac: ~/Library/Audio/Plug-Ins, Windows: %LOCALAPPDATA%/Programs/Common/VST3)"
       ON)

# JUCE
if(EXISTS "${VPB_ROOT}/JUCE/CMakeLists.txt")
    message(STATUS "Using JUCE from ${VPB_ROOT}/JUCE")
    add_subdirectory("${VPB_ROOT}/JUCE" "${CMAKE_BINARY_DIR}/JUCE")
else()
    set(_vpb_juce_dir "${VPB_ROOT}/build/juce-${VPB_JUCE_VERSION}")

    # A lock, so two plugins configuring at the same time don't both download.
    file(MAKE_DIRECTORY "${VPB_ROOT}/build")
    file(LOCK "${VPB_ROOT}/build/juce-download.lock" GUARD PROCESS TIMEOUT 900)

    if(NOT EXISTS "${_vpb_juce_dir}/CMakeLists.txt")
        set(_vpb_archive "${VPB_ROOT}/build/juce-${VPB_JUCE_VERSION}-download.tar.gz")
        set(_vpb_unpack  "${VPB_ROOT}/build/juce-${VPB_JUCE_VERSION}-unpacking")
        set(_vpb_url     "https://github.com/juce-framework/JUCE/archive/${VPB_JUCE_COMMIT}.tar.gz")

        message(STATUS "No JUCE folder found. Downloading JUCE ${VPB_JUCE_VERSION} (about 23 MB, one time only)...")
        file(REMOVE_RECURSE "${_vpb_unpack}" "${_vpb_juce_dir}")
        file(REMOVE "${_vpb_archive}")
        file(DOWNLOAD "${_vpb_url}" "${_vpb_archive}" STATUS _vpb_status TLS_VERIFY ON)
        list(GET _vpb_status 0 _vpb_code)
        if(NOT _vpb_code EQUAL 0)
            list(GET _vpb_status 1 _vpb_reason)
            file(REMOVE "${_vpb_archive}")
            message(FATAL_ERROR
                "JUCE DOWNLOAD FAILED (${_vpb_reason}).\n"
                "The build could not download JUCE from github.com. If your AI app asks "
                "before using the internet, approve network access for this step and try "
                "again. Otherwise check the internet connection and try again.\n"
                "URL: ${_vpb_url}")
        endif()

        file(SHA256 "${_vpb_archive}" _vpb_actual)
        if(NOT _vpb_actual STREQUAL VPB_JUCE_SHA256)
            file(REMOVE "${_vpb_archive}")
            message(FATAL_ERROR
                "JUCE FINGERPRINT MISMATCH.\n"
                "The downloaded JUCE file is not the exact file this project expects, so "
                "it was deleted and not used. Do not work around this check. Try once "
                "more; if it happens again, report it to the project maintainers.\n"
                "Expected SHA-256: ${VPB_JUCE_SHA256}\n"
                "Got:              ${_vpb_actual}")
        endif()

        file(ARCHIVE_EXTRACT INPUT "${_vpb_archive}" DESTINATION "${_vpb_unpack}")
        file(RENAME "${_vpb_unpack}/JUCE-${VPB_JUCE_COMMIT}" "${_vpb_juce_dir}")
        file(REMOVE_RECURSE "${_vpb_unpack}")
        file(REMOVE "${_vpb_archive}")
    else()
        message(STATUS "Using downloaded JUCE ${VPB_JUCE_VERSION} from ${_vpb_juce_dir}")
    endif()

    file(LOCK "${VPB_ROOT}/build/juce-download.lock" RELEASE)
    add_subdirectory("${_vpb_juce_dir}" "${CMAKE_BINARY_DIR}/JUCE")
endif()

# Install location on Windows: the per-user VST3 folder (no admin rights).
if(WIN32)
    file(TO_CMAKE_PATH "$ENV{LOCALAPPDATA}/Programs/Common/VST3" _vpb_user_vst3)
    set_property(GLOBAL PROPERTY JUCE_VST3_COPY_DIR "${_vpb_user_vst3}")
endif()

# Identity check
#
# Runs once per plugin at the end of its CMakeLists.txt. Stops the build with a
# plain message if the plugin's identity would clash with another plugin or
# break the installers. Rules (also in rules/plugin-conventions.md):
#   - Folder name and project() name match (letters and digits only).
#   - Codes are one capital letter then three lowercase letters.
#   - A plugin copied from a starter must not keep the starter's codes.
#   - No two plugins in plugins/ share a product name or a code pair.
#   - Names only use letters, digits, spaces, hyphens, underscores (and dots
#     for the company), so installers and file names stay safe.
function(_vpb_check_identity)
    set(target "${PROJECT_NAME}")
    if(NOT TARGET "${target}")
        return()
    endif()

    get_target_property(manufacturer "${target}" JUCE_PLUGIN_MANUFACTURER_CODE)
    get_target_property(code         "${target}" JUCE_PLUGIN_CODE)
    get_target_property(product      "${target}" JUCE_PRODUCT_NAME)
    get_target_property(company      "${target}" JUCE_COMPANY_NAME)
    get_target_property(bundle       "${target}" JUCE_BUNDLE_ID)
    get_filename_component(folder "${CMAKE_CURRENT_SOURCE_DIR}" NAME)

    set(problems "")

    string(TOLOWER "${folder}" folder_lower)
    string(TOLOWER "${target}" target_lower)
    if(NOT folder_lower STREQUAL target_lower)
        string(APPEND problems "\n  - The folder is called '${folder}' but project() says '${target}'. Make them the same.")
    endif()
    if(NOT target MATCHES "^[A-Za-z][A-Za-z0-9]*$")
        string(APPEND problems "\n  - The project name '${target}' must be letters and digits only, starting with a letter.")
    endif()
    foreach(value IN ITEMS "${manufacturer}" "${code}")
        if(NOT value MATCHES "^[A-Z][a-z][a-z][a-z]$")
            string(APPEND problems "\n  - The code '${value}' must be one capital letter followed by three lowercase letters, like Qzrk.")
        endif()
    endforeach()
    if(NOT product MATCHES "^[A-Za-z0-9][A-Za-z0-9 _-]*$")
        string(APPEND problems "\n  - PRODUCT_NAME '${product}' may only use letters, digits, spaces, hyphens and underscores.")
    endif()
    if(NOT company MATCHES "^[A-Za-z0-9][A-Za-z0-9 ._-]*$")
        string(APPEND problems "\n  - COMPANY_NAME '${company}' may only use letters, digits, spaces, dots, hyphens and underscores.")
    endif()
    if(NOT bundle MATCHES "^[a-z][a-z0-9]*(\\.[a-z0-9-]+)+$")
        string(APPEND problems "\n  - BUNDLE_ID '${bundle}' must look like com.yourname.pluginname (lowercase).")
    endif()

    # A copy of a starter that still uses the starter's codes.
    set(starters StarterEffect StarterSynth)
    if(NOT target IN_LIST starters)
        if(manufacturer STREQUAL "Ycmp" OR code STREQUAL "Stfx" OR code STREQUAL "Stsy")
            string(APPEND problems "\n  - This plugin still uses a starter plugin's codes (Ycmp, Stfx or Stsy). Give it its own random codes (START-HERE.md, step 2).")
        endif()
    endif()

    # Clashes with other plugins in this project.
    get_filename_component(plugins_dir "${CMAKE_CURRENT_SOURCE_DIR}" DIRECTORY)
    file(GLOB others "${plugins_dir}/*/CMakeLists.txt")
    foreach(other IN LISTS others)
        get_filename_component(other_dir "${other}" DIRECTORY)
        if(other_dir STREQUAL CMAKE_CURRENT_SOURCE_DIR)
            continue()
        endif()
        get_filename_component(other_name "${other_dir}" NAME)
        file(READ "${other}" text)
        string(REGEX MATCH "\n[ \t]*PRODUCT_NAME[ \t]+\"([^\"]*)\"" _ "${text}")
        set(other_product "${CMAKE_MATCH_1}")
        string(REGEX MATCH "\n[ \t]*PLUGIN_MANUFACTURER_CODE[ \t]+([A-Za-z0-9]+)" _ "${text}")
        set(other_manufacturer "${CMAKE_MATCH_1}")
        string(REGEX MATCH "\n[ \t]*PLUGIN_CODE[ \t]+([A-Za-z0-9]+)" _ "${text}")
        set(other_code "${CMAKE_MATCH_1}")
        string(TOLOWER "${other_product}" other_product_lower)
        string(TOLOWER "${product}" product_lower)
        if(other_product_lower STREQUAL product_lower)
            string(APPEND problems "\n  - plugins/${other_name} already uses the product name '${product}'. Pick another name.")
        endif()
        if(other_manufacturer STREQUAL manufacturer AND other_code STREQUAL code)
            string(APPEND problems "\n  - plugins/${other_name} already uses the codes ${manufacturer} ${code}. Pick a new random PLUGIN_CODE.")
        endif()
    endforeach()

    if(problems)
        message(FATAL_ERROR
            "PLUGIN IDENTITY PROBLEM in plugins/${folder}/CMakeLists.txt:${problems}\n"
            "Fix these in the identity block at the top of that file. Once anyone has "
            "used this plugin in a project, changing its codes or product name makes "
            "DAWs treat it as a different plugin, so saved projects lose it.")
    endif()
endfunction()
