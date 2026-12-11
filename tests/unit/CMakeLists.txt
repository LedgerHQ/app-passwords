# Included from the app root CMakeLists.txt, which owns the SDK subdirectory,
# LedgerUT and the `app` coverage library.
set(SRC_DIR ${PROJECT_SOURCE_DIR}/src)
set(FAKES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/fakes)

set(FAKE_SOURCES
    ${FAKES_DIR}/fake_sdk.c
    ${FAKES_DIR}/fake_vars.c
)

set(UT_INCLUDE_DIRS
    ${FAKES_DIR}
    ${LEDGER_APP_INCLUDE_DIRS}
    ${UT_INCLUDE_DIRS_SDK}
)

# Both UI files, on top of the real storage and settings
set(UI_SOURCES
    ${SRC_DIR}/ui/ui_passwords.c
    ${SRC_DIR}/ui/menu_nbgl.c
    ${SRC_DIR}/password.c
    ${SRC_DIR}/password_list.c
    ${SRC_DIR}/metadata.c
    ${SRC_DIR}/options.c
    ${SRC_DIR}/globals.c
    ${SRC_DIR}/error.c
    ${FAKE_SOURCES}
    ${FAKES_DIR}/fake_glyphs.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ui_test_helpers.c
)

set(UI_MOCK_HEADERS
    ${LEDGER_SDK_ROOT}/lib_nbgl/include/nbgl_use_case.h
    ${LEDGER_SDK_ROOT}/lib_standard_app/main_std_app.h
    ${LEDGER_SDK_ROOT}/lib_standard_app/io.h
    ${SRC_DIR}/dispatcher.h
    ${SRC_DIR}/password_typing.h
)

set(UT_COMPILE_DEFS
    ${UT_COMPILE_DEFS_SDK}
    USE_CTAES
)

#######################################################################
#                        LedgerUT test suites                         #
#######################################################################
ledger_unit_tests_add_test(
    NAME         test_password_list
    SOURCES      ${SRC_DIR}/password_list.c
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_error
    SOURCES      ${SRC_DIR}/error.c
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_hid_mapping
    SOURCES      ${SRC_DIR}/hid_mapping.c
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

# Every demo password of the largest POPULATE level is created
ledger_unit_tests_add_test(
    NAME         test_populate
    SOURCES      ${SRC_DIR}/tests/tests.c
                 ${SRC_DIR}/password.c
                 ${SRC_DIR}/metadata.c
                 ${SRC_DIR}/options.c
                 ${SRC_DIR}/globals.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${SRC_DIR}/password_typing.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS} POPULATE=3
)

ledger_unit_tests_add_test(
    NAME         test_password
    SOURCES      ${SRC_DIR}/password.c
                 ${SRC_DIR}/metadata.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${SRC_DIR}/options.h
                 ${SRC_DIR}/password_typing.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_dump_metadatas
    SOURCES      ${SRC_DIR}/apdu_handlers/dump_metadatas.c
                 ${SRC_DIR}/metadata.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${SRC_DIR}/ui/ui.h
                 ${LEDGER_SDK_ROOT}/lib_standard_app/io.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_load_metadatas
    SOURCES      ${SRC_DIR}/apdu_handlers/load_metadatas.c
                 ${SRC_DIR}/metadata.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${SRC_DIR}/ui/ui.h
                 ${LEDGER_SDK_ROOT}/lib_standard_app/io.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_get_app_config
    SOURCES      ${SRC_DIR}/apdu_handlers/get_app_config.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${SRC_DIR}/ui/ui.h
                 ${LEDGER_SDK_ROOT}/lib_standard_app/io.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_dispatcher
    SOURCES      ${SRC_DIR}/dispatcher.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${SRC_DIR}/apdu_handlers/handlers.h
                 ${LEDGER_SDK_ROOT}/lib_standard_app/io.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_options
    SOURCES      ${SRC_DIR}/options.c
                 ${SRC_DIR}/globals.c
                 ${FAKE_SOURCES}
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_password_generation
    SOURCES      ${SRC_DIR}/password_generation.c
                 ${SRC_DIR}/ctr_drbg.c
                 ${SRC_DIR}/ctaes/ctaes.c
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_password_typing
    SOURCES      ${SRC_DIR}/password_typing.c
                 ${SRC_DIR}/password_generation.c
                 ${SRC_DIR}/password_path.c
                 ${SRC_DIR}/hid_mapping.c
                 ${SRC_DIR}/ctr_drbg.c
                 ${SRC_DIR}/ctaes/ctaes.c
                 ${FAKE_SOURCES}
    MOCK_HEADERS ${LEDGER_SDK_ROOT}/lib_cxng/include/lcx_sha256.h
                 ${LEDGER_SDK_ROOT}/include/os_seed.h
                 ${LEDGER_SDK_ROOT}/io/include/os_io_seph_cmd.h
                 ${LEDGER_SDK_ROOT}/lib_stusb/include/usbd_ledger.h
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME         test_password_path
    SOURCES      ${SRC_DIR}/password_path.c
    INCLUDE_DIRS ${UT_INCLUDE_DIRS}
    COMPILE_DEFS ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME            test_ui_passwords
    SOURCES         ${UI_SOURCES}
    MOCK_HEADERS    ${UI_MOCK_HEADERS}
    INCLUDE_DIRS    ${UT_INCLUDE_DIRS}
    COMPILE_DEFS    ${UT_COMPILE_DEFS}
)

ledger_unit_tests_add_test(
    NAME            test_menu_nbgl
    SOURCES         ${UI_SOURCES}
    MOCK_HEADERS    ${UI_MOCK_HEADERS}
    INCLUDE_DIRS    ${UT_INCLUDE_DIRS}
    COMPILE_DEFS    ${UT_COMPILE_DEFS}
)
