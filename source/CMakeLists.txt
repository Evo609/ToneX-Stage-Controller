cmake_minimum_required(VERSION 3.16)

# This allows building development and production configs side by side,
# without having them influence each other.
set(SDKCONFIG "${CMAKE_BINARY_DIR}/sdkconfig")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Force Ninja to use response files so command lines stay under the Windows limit
set(CMAKE_NINJA_FORCE_RESPONSE_FILE ON CACHE INTERNAL "")

# The version in the image header: the board in it tells a flashing tool what it is looking at
# a new version number has to reach the header without a clean build
# The edition for the IK firmware has a version of its own: a flashing tool must not take one for the other
if(SDKCONFIG_DEFAULTS MATCHES "ws43B_tonex")
    set(OPENRIG_VERSION_FILE "${CMAKE_CURRENT_LIST_DIR}/version_tonex.txt")
    set(OPENRIG_VERSION_PREFIX "tonex-ws43b-")
elseif(SDKCONFIG_DEFAULTS MATCHES "ws169land_tonex")
    set(OPENRIG_VERSION_FILE "${CMAKE_CURRENT_LIST_DIR}/version_tonex.txt")
    set(OPENRIG_VERSION_PREFIX "tonex-ws169l-")
else()
    set(OPENRIG_VERSION_FILE "${CMAKE_CURRENT_LIST_DIR}/version.txt")
    set(OPENRIG_VERSION_PREFIX "openrig-ws43b-")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${OPENRIG_VERSION_FILE}")
file(STRINGS "${OPENRIG_VERSION_FILE}" OPENRIG_CONTROLLER_VERSION LIMIT_COUNT 1)
set(PROJECT_VER "${OPENRIG_VERSION_PREFIX}${OPENRIG_CONTROLLER_VERSION}")
project(TonexController)

if(CONFIG_TONEX_CONTROLLER_DISPLAY_FULL_UI)
    # Flash the custom skins partition
    set(partition skins)
    idf_build_get_property(project_dir PROJECT_DIR)

    if(CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_WAVESHARE_43B OR CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_JC4880P4 OR CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_WAVESHARE_7B OR CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_WAVESHARE_43C)
        set(image_file ${project_dir}/skin_images/16bit/skins.bin)
    endif()

    if(CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_WAVESHARE_43DEVONLY)
        set(image_file ${project_dir}/skin_images/16bit/skins_minimal.bin)
    endif()

    if(CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_WAVESHARE_35B OR CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_JC3248W535 OR CONFIG_TONEX_CONTROLLER_HARDWARE_PLATFORM_PIRATE_MIDI_POLAR_MAX_V2)
        set(image_file ${project_dir}/skin_images/16bitswapped/skins.bin)
    endif()

    partition_table_get_partition_info(offset "--partition-name ${partition}" "offset")
    esptool_py_flash_target_image(flash "${partition}" "${offset}" "${image_file}")
endif()