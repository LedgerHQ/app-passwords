#*******************************************************************************
#   Ledger App
#   (c) 2017-2025 Ledger
#
#  Licensed under the Apache License, Version 2.0 (the "License");
#  you may not use this file except in compliance with the License.
#  You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
#  Unless required by applicable law or agreed to in writing, software
#  distributed under the License is distributed on an "AS IS" BASIS,
#  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#  See the License for the specific language governing permissions and
#  limitations under the License.
#*******************************************************************************

# The minimum CMake version is set by the SDK presets (CMakePresets.json)
cmake_minimum_required(VERSION ${LEDGER_CMAKE_MINIMUM_VERSION})

# Application version
project(app-passwords VERSION 1.5.2 LANGUAGES C)

# Test-only APDU, and no USB HID keyboard (tests only)
option(TESTING "Build the test-only APDU, without the USB HID keyboard (tests only)" OFF)
# Demo passwords created on the first start, for tests only:
# 1: password1 to password3 (CI builds), 2: 20 varied nicknames (no slices), 3: 45 (3 slices)
set(POPULATE 0 CACHE STRING "Demo passwords created on the first start (tests only)")

include($ENV{BOLOS_SDK}/cmake/LedgerApp.cmake)

# USB HID keyboard, used to type the passwords
if(NOT TESTING)
    set(APP_USB_HIDKBD USB_HIDKBD)
endif()

ledger_app(
    # Application name
    NAME        "Passwords"

    # Settings "Developer" line, and copyright holder ("(c) <year>" is prepended)
    AUTHOR      "Ledger"
    COPYRIGHT   "Ledger SAS"

    # Application variants
    VARIANT_PARAM NONE
    VARIANTS      pwmgr

    # Application icons
    ICON_NANOX  icons/nanox_icon_passwords.gif
    ICON_NANOS2 icons/nanox_icon_passwords.gif
    ICON_STAX   icons/stax_icon_passwords.gif
    ICON_FLEX   icons/flex_icon_passwords.png
    ICON_APEX_P icons/apex_icon_passwords.png

    # Home Screen icon of the Nano devices, generated from the App icon
    ICON_HOME_NANO glyphs/home_passwords_14px.gif

    # Application glyphs
    GLYPHS_DIR  glyphs

    # Application allowed derivation curves and paths
    CURVES      secp256k1
    PATHS       "5265220'"

    PERMISSIONS
        GLOBAL_PIN

    FEATURES
        NBGL_KEYBOARD
        ${APP_USB_HIDKBD}

    DISABLE
        STANDARD_U2F
        OS_IO_STACK_USE
)

target_compile_definitions(app PRIVATE USE_CTAES)

if(TESTING)
    message(STATUS "TESTING ENABLED")
    target_compile_definitions(app PRIVATE TESTING)
endif()

if(NOT POPULATE STREQUAL "0")
    message(STATUS "POPULATE ENABLED")
    target_compile_definitions(app PRIVATE POPULATE=${POPULATE})
endif()

########################################
#              Unit tests              #
########################################
if(BUILD_UNIT_TESTS)
    target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/fakes)
    add_subdirectory(tests/unit)
endif()
