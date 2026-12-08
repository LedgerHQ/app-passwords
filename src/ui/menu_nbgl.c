
/*****************************************************************************
 *   Password Manager application
 *   (c) 2017-2023 Ledger SAS
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *****************************************************************************/

#include "os.h"
#include "glyphs.h"
#include "nbgl_use_case.h"
#include "main_std_app.h"
#include "status_words.h"

#include "io.h"
#include "ui.h"
#include "dispatcher.h"
#include "globals.h"
#include "options.h"
#include "password.h"

#define MAX_ERROR_MSG_SIZE 100
static char errorMessage[MAX_ERROR_MSG_SIZE] = {0};

// Icon shown on the backup/restore approval screen. The large round icons only
// exist on touch screens, so fall back to a small alert glyph on the Nano range.
#ifdef SCREEN_SIZE_WALLET
#define APPROVAL_ICON IMPORTANT_CIRCLE_ICON
#else
#define APPROVAL_ICON C_Alert_circle_14px
#endif

// clang-format off

/**
 * @brief Token to catch events in UI callbacks
 *
 */
enum {
    UPPERCASE_TOKEN = FIRST_USER_TOKEN,
    LOWERCASE_TOKEN,
    NUMBERS_TOKEN,
    BARS_TOKEN,
    EXT_SYMBOLS_TOKEN,
    NO_ENTER_TOKEN,
    SORT_TOKEN,
    KBD_TOKEN,
    LENGTH_TOKEN,
    CHARSET_BAR_TOKEN,
    LENGTH_BAR_TOKEN,
    KBD_BAR_TOKEN,
    CHOICE_WRITE_TOKEN,
    CHOICE_DISPLAY_TOKEN,
    CHOICE_CREATE_TOKEN,
    CHOICE_DELETE_TOKEN,
    CHOICE_DELETE_ALL_TOKENS,
};

/**
 * @brief Settings: character types switches IDs
 *
 */
enum {
    UPPERCASE_ID = 0,
    LOWERCASE_ID,
    NUMBERS_ID,
    BARS_ID,
    EXT_SYMBOLS_ID,
    CHARSET_SWITCHES_NB,
};

/**
 * @brief Settings: BARS_LIST entries IDs, each opening a sub-menu
 *
 */
enum {
    CHARSET_BAR_ID = 0,
    LENGTH_BAR_ID,
    KBD_BAR_ID,
    SETTINGS_BARS_NB,
};

/**
 * @brief Settings: Keyboard layout IDs
 *
 */
enum {
    KBD_QWERTY_ID = 0,
    KBD_QWERTY_INTL_ID,
    KBD_AZERTY_ID,
    KBD_QWERTZ_ID,
    KBD_OPTIONS_NB,
};

/**
 * @brief Settings: password length IDs
 *
 */
#define LENGTH_OPTIONS_NB 10

/**
 * @brief Settings: switches IDs of the main settings page
 *
 */
enum {
    ENTER_SWITCH_ID = 0,
    SORT_SWITCH_ID,
    OPTION_SWITCHES_NB,
};

/**
 * @brief Settings: contents indexes
 *
 */
enum {
    SETTING_SUB_MENUS,
    SETTING_ENTER,
    SETTING_CONTENTS_NB,
};

static void display_home_page(void);

// Settings switches: the character types, in their sub-menu, and the main page ones
static nbgl_contentSwitch_t switches[CHARSET_SWITCHES_NB] = {0};
static nbgl_contentSwitch_t optionSwitches[OPTION_SWITCHES_NB] = {0};

// Settings keyboard layouts
static const char *const availableKbd[KBD_OPTIONS_NB] = {"QWERTY", "QWERTY INT.", "AZERTY", "QWERTZ (DE)"};
bool kbdMappingInit = false;

// Settings password lengths
static const uint8_t availableLengths[LENGTH_OPTIONS_NB] = {4, 6, 8, 12, 16, 20, 24, 32, 48, 64};
static const char *const availableLengthNames[LENGTH_OPTIONS_NB] = {
    "4 digits (PIN)", "6 digits (PIN)", "8 characters", "12 characters", "16 characters",
    "20 characters",  "24 characters",  "32 characters", "48 characters", "64 characters"};

// App info
#define SETTING_INFO_NB 3
static const char* const INFO_TYPES[SETTING_INFO_NB] = {"Version", "Developer", "Copyright"};
static const char* const INFO_CONTENTS[SETTING_INFO_NB] = {APPVERSION,
                                                          APP_METADATA_AUTHOR,
                                                          APP_METADATA_COPYRIGHT};
static const nbgl_contentInfoList_t infoList = {
    .nbInfos = SETTING_INFO_NB,
    .infoTypes = INFO_TYPES,
    .infoContents = INFO_CONTENTS,
};

// Home and settings content definitions
static nbgl_content_t contents[SETTING_CONTENTS_NB] = {0};
static const nbgl_genericContents_t settingContents = {
    .callbackCallNeeded = false,
    .contentsList = contents,
    .nbContents = SETTING_CONTENTS_NB
};
static nbgl_homeAction_t homeAction = {0};

// Settings BARS_LIST entries, also used as the titles of their sub-menus (and of the
// first-launch keyboard layout page). Keep one source of truth.
static const char *const settingsBarsTexts[SETTINGS_BARS_NB] = {"Character types",
                                                                "Password length",
                                                                "Host keyboard"};
static const uint8_t     settingsBarsTokens[SETTINGS_BARS_NB] = {CHARSET_BAR_TOKEN,
                                                                 LENGTH_BAR_TOKEN,
                                                                 KBD_BAR_TOKEN};

// The character types switches, and the password length and keyboard layout CHOICES_LIST,
// live in sub-menus reached from the BARS_LIST entries. The layout one is also the
// first-launch post-disclaimer page.
static nbgl_content_t charsetSwitchesContent  = {0};
static nbgl_content_t kbdLayoutChoicesContent = {0};
static nbgl_content_t lengthChoicesContent    = {0};

#ifdef SCREEN_SIZE_WALLET
// Settings page of the BARS_LIST entries, and lengths shown per sub-menu page.
static uint8_t settingsBarsPage = 0;
static uint8_t lengthsPerPage = 0;
#endif

// Main Action menu choices
#define ACTIONS_NB 5
// Only the "Create" entry is shown when the database is empty.
#define CREATE_ACTION_INDEX 2
static const char *const barsTexts[ACTIONS_NB] = {
    "Type a password",
    "Show a password",
    "Create a new password",
    "Delete a password",
    "Delete all passwords"
};
static const uint8_t barsToken[ACTIONS_NB] = {
    CHOICE_WRITE_TOKEN,
    CHOICE_DISPLAY_TOKEN,
    CHOICE_CREATE_TOKEN,
    CHOICE_DELETE_TOKEN,
    CHOICE_DELETE_ALL_TOKENS
};

// Callback to trigger with password offset - print, display or delete
pwd_actionCallback_t selector_callback = NULL;

// clang-format on

/**
 * @brief Re-enter the settings on `page`
 */
static void return_to_settings_at(uint8_t page) {
    nbgl_useCaseHomeAndSettings(APPNAME,
                                &ICON_APP_HOME,
#ifdef SCREEN_SIZE_WALLET
                                "Create, type and display\npasswords through\nyour device",
#else
                                "Manage passwords on your device",
#endif
                                page,
                                &settingContents,
                                &infoList,
                                &homeAction,
                                app_exit);
}

/**
 * @brief Quit callbacks for the sub-menus: back to the settings page holding their entry. On
 *        Nano the horizontal flow has one step per BARS_LIST entry, in SETTINGS_BARS_NB order.
 */
static void return_to_charset_setting(void) {
#ifdef SCREEN_SIZE_WALLET
    return_to_settings_at(settingsBarsPage);
#else
    return_to_settings_at(CHARSET_BAR_ID);
#endif
}

static void return_to_kbd_setting(void) {
#ifdef SCREEN_SIZE_WALLET
    return_to_settings_at(settingsBarsPage);
#else
    return_to_settings_at(KBD_BAR_ID);
#endif
}

static void return_to_length_setting(void) {
#ifdef SCREEN_SIZE_WALLET
    return_to_settings_at(settingsBarsPage);
#else
    return_to_settings_at(LENGTH_BAR_ID);
#endif
}

/**
 * @brief Settings sub-menu opened from the "Character types" BARS_LIST entry
 *
 * @param[in] page sub-menu page to open on
 */
static void display_charset_sub_menu(uint8_t page) {
    static const nbgl_genericContents_t charsetContents = {
        .callbackCallNeeded = false,
        .contentsList = &charsetSwitchesContent,
        .nbContents = 1,
    };
    nbgl_useCaseGenericConfiguration(settingsBarsTexts[CHARSET_BAR_ID],
                                     page,
                                     &charsetContents,
                                     return_to_charset_setting);
}

/**
 * @brief Settings sub-menu opened from the "Password length" BARS_LIST entry
 */
static void display_length_sub_menu(void) {
    static const nbgl_genericContents_t lengthChoiceContents = {
        .callbackCallNeeded = false,
        .contentsList = &lengthChoicesContent,
        .nbContents = 1,
    };
#ifdef SCREEN_SIZE_WALLET
    lengthsPerPage = nbgl_useCaseGetNbChoicesInPage(LENGTH_OPTIONS_NB,
                                                    &lengthChoicesContent.content.choicesList,
                                                    0,
                                                    false);
#endif
    nbgl_useCaseGenericConfiguration(settingsBarsTexts[LENGTH_BAR_ID],
                                     0,
                                     &lengthChoiceContents,
                                     return_to_length_setting);
}

/**
 * @brief Settings sub-menu opened from the "Host keyboard" BARS_LIST entry. Reuses
 *        kbdLayoutChoicesContent (same CHOICES_LIST as the first-launch page).
 */
static void display_kbd_sub_menu(void) {
    static const nbgl_genericContents_t kbdChoiceContents = {
        .callbackCallNeeded = false,
        .contentsList = &kbdLayoutChoicesContent,
        .nbContents = 1,
    };
    nbgl_useCaseGenericConfiguration(settingsBarsTexts[KBD_BAR_ID],
                                     0,
                                     &kbdChoiceContents,
                                     return_to_kbd_setting);
}

/**
 * @brief Index of the stored password length in availableLengths
 */
static uint8_t password_length_index(void) {
    const uint8_t length = get_password_length();
    for (uint8_t i = 0; i < LENGTH_OPTIONS_NB; i++) {
        if (availableLengths[i] == length) {
            return i;
        }
    }
    return 0;
}

// Character types sub-menu page to come back to after refusing a change.
static uint8_t charsetRefusalPage = 0;

static void return_after_charset_refusal(void) {
    display_charset_sub_menu(charsetRefusalPage);
}

/**
 * @brief Toggle a charset setting, unless no letters, numbers or special characters would remain
 *        enabled, or the password length is a PIN one and the charset would no longer be numbers
 *        only
 *
 * @param[in] bitflag charset setting to toggle
 * @param[in] page sub-menu page to come back to after a refusal
 */
static void toggle_charset_setting(uint8_t bitflag, int page) {
    const uint8_t sets = get_charset_options() ^ bitflag;
    const char *refusal = NULL;
    // Separators alone are too weak, and an empty charset would silently mean all the sets.
    if ((sets & (uint8_t) ~SEPARATOR_SETS) == 0) {
        refusal = "Keep letters, numbers\nor special characters";
    } else if (!password_length_fits_charsets(get_password_length(), sets)) {
        refusal = "PIN lengths need\nnumbers only";
    }
    if (refusal != NULL) {
        charsetRefusalPage = (uint8_t) page;
        nbgl_useCaseStatus(refusal, false, return_after_charset_refusal);
        return;
    }
    set_charset_option(bitflag);
}

/**
 * @brief Settings Action callback
 *
 * @param[in] token button Id pressed
 * @param[in] index widget index on the page
 * @param[in] page index of the page
 *
 */
static void controls_callback(int token, uint8_t index, int page) {
    // NBGL re-reads switches[].initState on every page re-render, so we must
    // keep it in sync with NVM after each toggle (otherwise an exit/re-enter
    // would show the pre-toggle value).
    switch (token) {
        case UPPERCASE_TOKEN:
            toggle_charset_setting(UPPERCASE_BITFLAG, page);
            switches[UPPERCASE_ID].initState = has_charset_option(UPPERCASE_BITFLAG);
            break;
        case LOWERCASE_TOKEN:
            toggle_charset_setting(LOWERCASE_BITFLAG, page);
            switches[LOWERCASE_ID].initState = has_charset_option(LOWERCASE_BITFLAG);
            break;
        case NUMBERS_TOKEN:
            toggle_charset_setting(NUMBERS_BITFLAG, page);
            switches[NUMBERS_ID].initState = has_charset_option(NUMBERS_BITFLAG);
            break;
        case BARS_TOKEN:
            toggle_charset_setting(BARS_BITFLAG, page);
            switches[BARS_ID].initState = has_charset_option(BARS_BITFLAG);
            break;
        case EXT_SYMBOLS_TOKEN:
            toggle_charset_setting(EXT_SYMBOLS_BITFLAG, page);
            switches[EXT_SYMBOLS_ID].initState = has_charset_option(EXT_SYMBOLS_BITFLAG);
            break;
        case NO_ENTER_TOKEN:
            change_enter_options();
            optionSwitches[ENTER_SWITCH_ID].initState = N_storage.press_enter_after_typing;
            break;
        case SORT_TOKEN:
            change_passwords_order();
            optionSwitches[SORT_SWITCH_ID].initState = passwords_sorted_alphabetically();
            break;
        case KBD_TOKEN: {
#ifdef SCREEN_SIZE_WALLET
            // On touch screens NBGL forwards the index within the current page.
            const uint8_t choice =
                (uint8_t) page *
                    nbgl_useCaseGetNbChoicesInPage(KBD_OPTIONS_NB,
                                                   &kbdLayoutChoicesContent.content.choicesList,
                                                   0,
                                                   false) +
                index;
#else
            const uint8_t choice = index;
#endif
            switch (choice) {
                case KBD_QWERTY_ID:
                    set_keyboard_layout(HID_MAPPING_QWERTY);
                    break;
                case KBD_QWERTY_INTL_ID:
                    set_keyboard_layout(HID_MAPPING_QWERTY_INTL);
                    break;
                case KBD_AZERTY_ID:
                    set_keyboard_layout(HID_MAPPING_AZERTY);
                    break;
                case KBD_QWERTZ_ID:
                    set_keyboard_layout(HID_MAPPING_QWERTZ);
                    break;
                default:
                    break;
            }
            if (choice < KBD_OPTIONS_NB) {
                kbdLayoutChoicesContent.content.choicesList.initChoice = choice;
            }
            // Auto-exit only on the first-launch (post-disclaimer) flow.
            if (kbdMappingInit) {
                kbdMappingInit = false;
                display_home_page();
            }
            break;
        }
        case LENGTH_TOKEN: {
#ifdef SCREEN_SIZE_WALLET
            // On touch screens NBGL forwards the index within the current page.
            const size_t choice = (size_t) page * lengthsPerPage + index;
#else
            const size_t choice = index;
#endif
            if (choice < LENGTH_OPTIONS_NB) {
                if (!password_length_fits_charsets(availableLengths[choice],
                                                   get_charset_options())) {
                    nbgl_useCaseStatus("PIN lengths need\nnumbers only",
                                       false,
                                       display_length_sub_menu);
                    break;
                }
                set_password_length(availableLengths[choice]);
            }
            lengthChoicesContent.content.choicesList.initChoice = password_length_index();
            break;
        }
        case CHARSET_BAR_TOKEN:
#ifdef SCREEN_SIZE_WALLET
            settingsBarsPage = (uint8_t) page;
#endif
            display_charset_sub_menu(0);
            break;
        case KBD_BAR_TOKEN:
#ifdef SCREEN_SIZE_WALLET
            settingsBarsPage = (uint8_t) page;
#endif
            display_kbd_sub_menu();
            break;
        case LENGTH_BAR_TOKEN:
#ifdef SCREEN_SIZE_WALLET
            settingsBarsPage = (uint8_t) page;
#endif
            display_length_sub_menu();
            break;
        default:
            break;
    }
}

/**
 * @brief Init settings parameters
 *
 */
static void init_settings(void) {
    // Initialize switches data
    // ------------------------
    switches[UPPERCASE_ID].initState = has_charset_option(UPPERCASE_BITFLAG);
    switches[UPPERCASE_ID].text = "Use uppercase";
    switches[UPPERCASE_ID].token = UPPERCASE_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    switches[UPPERCASE_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    switches[LOWERCASE_ID].initState = has_charset_option(LOWERCASE_BITFLAG);
    switches[LOWERCASE_ID].text = "Use lowercase";
    switches[LOWERCASE_ID].token = LOWERCASE_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    switches[LOWERCASE_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    switches[NUMBERS_ID].initState = has_charset_option(NUMBERS_BITFLAG);
    switches[NUMBERS_ID].text = "Use numbers";
    switches[NUMBERS_ID].token = NUMBERS_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    switches[NUMBERS_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    switches[BARS_ID].initState = has_charset_option(BARS_BITFLAG);
    switches[BARS_ID].text = "Use separators";
    switches[BARS_ID].subText = "('-', ' ', '_')";
    switches[BARS_ID].token = BARS_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    switches[BARS_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    switches[EXT_SYMBOLS_ID].initState = has_charset_option(EXT_SYMBOLS_BITFLAG);
#ifdef SCREEN_SIZE_WALLET
    switches[EXT_SYMBOLS_ID].text = "Use special characters";
#else
    switches[EXT_SYMBOLS_ID].text = "Use special chars";
#endif
    switches[EXT_SYMBOLS_ID].token = EXT_SYMBOLS_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    switches[EXT_SYMBOLS_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    optionSwitches[ENTER_SWITCH_ID].initState = N_storage.press_enter_after_typing;
    optionSwitches[ENTER_SWITCH_ID].text = "Press enter";
    optionSwitches[ENTER_SWITCH_ID].subText = "after writing the password";
    optionSwitches[ENTER_SWITCH_ID].token = NO_ENTER_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    optionSwitches[ENTER_SWITCH_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    optionSwitches[SORT_SWITCH_ID].initState = passwords_sorted_alphabetically();
    optionSwitches[SORT_SWITCH_ID].text = "Alphabetical order";
    optionSwitches[SORT_SWITCH_ID].subText = "for the passwords list";
    optionSwitches[SORT_SWITCH_ID].token = SORT_TOKEN;
#ifdef HAVE_PIEZO_SOUND
    optionSwitches[SORT_SWITCH_ID].tuneId = TUNE_TAP_CASUAL;
#endif

    // Initialize settings content
    // ---------------------------
    charsetSwitchesContent.type = SWITCHES_LIST;
    charsetSwitchesContent.content.switchesList.nbSwitches = CHARSET_SWITCHES_NB;
    charsetSwitchesContent.content.switchesList.switches = switches;
    charsetSwitchesContent.contentActionCallback = controls_callback;

    contents[SETTING_ENTER].type = SWITCHES_LIST;
    contents[SETTING_ENTER].content.switchesList.nbSwitches = OPTION_SWITCHES_NB;
    contents[SETTING_ENTER].content.switchesList.switches = optionSwitches;
    contents[SETTING_ENTER].contentActionCallback = controls_callback;

    // "Character types", "Password length" and "Host keyboard" entries, each opening a
    // sub-menu. Nano draws a downward chevron, touch screens a push icon, on every bar.
    contents[SETTING_SUB_MENUS].type = BARS_LIST;
    contents[SETTING_SUB_MENUS].content.barsList.nbBars = SETTINGS_BARS_NB;
    contents[SETTING_SUB_MENUS].content.barsList.barTexts = settingsBarsTexts;
    contents[SETTING_SUB_MENUS].content.barsList.tokens = settingsBarsTokens;
    contents[SETTING_SUB_MENUS].contentActionCallback = controls_callback;

    kbdLayoutChoicesContent.type = CHOICES_LIST;
    kbdLayoutChoicesContent.content.choicesList.nbChoices = KBD_OPTIONS_NB;
    kbdLayoutChoicesContent.content.choicesList.names = availableKbd;
    kbdLayoutChoicesContent.content.choicesList.token = KBD_TOKEN;
    kbdLayoutChoicesContent.contentActionCallback = controls_callback;
    if (N_storage.keyboard_layout != HID_MAPPING_NONE) {
        kbdLayoutChoicesContent.content.choicesList.initChoice = N_storage.keyboard_layout - 1;
    }
#ifdef SCREEN_SIZE_WALLET
    contents[SETTING_SUB_MENUS].content.barsList.tuneId = TUNE_TAP_CASUAL;
    kbdLayoutChoicesContent.content.choicesList.tuneId = TUNE_TAP_CASUAL;
#else
    kbdLayoutChoicesContent.content.choicesList.selectionIcon = &C_icon_validate_10;
    kbdLayoutChoicesContent.content.choicesList.title = settingsBarsTexts[KBD_BAR_ID];
    lengthChoicesContent.content.choicesList.selectionIcon = &C_icon_validate_10;
    lengthChoicesContent.content.choicesList.title = settingsBarsTexts[LENGTH_BAR_ID];
#endif

    lengthChoicesContent.type = CHOICES_LIST;
    lengthChoicesContent.content.choicesList.nbChoices = LENGTH_OPTIONS_NB;
    lengthChoicesContent.content.choicesList.names = availableLengthNames;
    lengthChoicesContent.content.choicesList.token = LENGTH_TOKEN;
    lengthChoicesContent.contentActionCallback = controls_callback;
#ifdef SCREEN_SIZE_WALLET
    lengthChoicesContent.content.choicesList.tuneId = TUNE_TAP_CASUAL;
#endif
    lengthChoicesContent.content.choicesList.initChoice = password_length_index();

    // Initialize Home page Action
    // ---------------------------
    homeAction.text = "Tap to manage";
    homeAction.callback = display_choice_page;
}

/**
 * @brief Home page Action control callback
 *
 * @param[in] token button Id pressed
 * @param[in] index widget index on the page
 *
 */
static void choice_callback(const int token, const uint8_t index) {
    UNUSED(index);
    switch (token) {
        case CHOICE_WRITE_TOKEN:
            selector_callback = type_password_cb;
            display_password_list();
            break;
        case CHOICE_DISPLAY_TOKEN:
            selector_callback = show_password_cb;
            display_password_list();
            break;
        case CHOICE_CREATE_TOKEN:
            display_create_pwd();
            break;
        case CHOICE_DELETE_TOKEN:
            selector_callback = confirm_password_deletion_cb;
            display_password_list();
            break;
        case CHOICE_DELETE_ALL_TOKENS:
            confirm_all_passwords_deletion();
            break;
    }
}

/**
 * @brief Home page Action navigation callback
 *
 * @param[in] page index of the page
 * @param[out] content pointer to the content structure
 * @return true if the navigation was successful, false otherwise
 *
 */
static bool choice_navigation_callback(const uint8_t page, nbgl_pageContent_t *content) {
    UNUSED(page);
    content->type = BARS_LIST;
    if (N_storage.metadata_count == 0) {
        content->barsList.nbBars = 1;
        content->barsList.barTexts = &barsTexts[CREATE_ACTION_INDEX];
        content->barsList.tokens = &barsToken[CREATE_ACTION_INDEX];
    } else {
        content->barsList.nbBars = ACTIONS_NB;
        content->barsList.barTexts = barsTexts;
        content->barsList.tokens = barsToken;
    }
#ifdef HAVE_PIEZO_SOUND
    content->barsList.tuneId = TUNE_TAP_CASUAL;
#endif
    return true;
}

/**
 * @brief Home page Action callback
 *
 */
void display_choice_page(void) {
    nbgl_useCaseNavigableContent(
#ifdef SCREEN_SIZE_WALLET
        "What do you want to do?",
#else
        "Which action?",
#endif
        0,
        1,
        display_home_page,
        choice_navigation_callback,
        choice_callback);
}

/**
 * @brief Display the App Home page
 *
 */
static void display_home_page(void) {
    nbgl_useCaseHomeAndSettings(APPNAME,
                                &ICON_APP_HOME,
#ifdef SCREEN_SIZE_WALLET
                                "Create, type and display\npasswords through\nyour device",
#else
                                "Manage passwords on your device",
#endif
                                INIT_HOME_PAGE,
                                &settingContents,
                                &infoList,
                                &homeAction,
                                app_exit);
}

/**
 * @brief Back/quit callback while on the first-launch keyboard layout page
 * @note If the user exits without picking a layout, default to QWERTY in NVM
 *       (rather than leaving keyboard_layout at HID_MAPPING_NONE, which would
 *       force the disclaimer + layout page to re-appear at every startup
 *       while still silently behaving like QWERTY at typing time). The user
 *       can change the layout later via the regular settings.
 *       kbdMappingInit is also cleared so a subsequent layout selection
 *       through the regular settings does not unexpectedly re-trigger the
 *       transition-to-home redirect in controls_callback().
 */
static void startup_kbd_quit_callback(void) {
    set_keyboard_layout(HID_MAPPING_QWERTY);
    kbdLayoutChoicesContent.content.choicesList.initChoice = KBD_QWERTY_ID;
    kbdMappingInit = false;
    display_home_page();
}

/**
 * @brief First-launch keyboard layout selection page
 * @note Shown right after the disclaimer is accepted. We deliberately use
 *       nbgl_useCaseGenericConfiguration with only the KBD_TYPE content
 *       rather than jumping into the full settings flow: this keeps the
 *       startup navigation isolated from the home/settings navigation.
 *       Once the user picks a layout, controls_callback's KBD_TOKEN branch
 *       clears kbdMappingInit and calls display_home_page().
 */
static void display_kbd_layout_selection(void) {
    static const nbgl_genericContents_t kbdLayoutOnlyContents = {
        .callbackCallNeeded = false,
        .contentsList = &kbdLayoutChoicesContent,
        .nbContents = 1,
    };
    nbgl_useCaseGenericConfiguration(settingsBarsTexts[KBD_BAR_ID],
                                     0,
                                     &kbdLayoutOnlyContents,
                                     startup_kbd_quit_callback);
}

/**
 * @brief UI startup callback
 * @note At 1st init of the app, it allows the user to select the keyboard type
 *
 * @param[in] confirm if the user accepts the disclaimer
 *
 */
static void startup_callback(bool confirm) {
    if (confirm) {
        kbdMappingInit = true;
        display_kbd_layout_selection();
    } else {
        app_exit();
    }
}

/**
 * @brief UI entry point
 *
 */
void ui_idle(void) {
    // The host can replace the password page without going through its back callback.
    clear_displayed_password();
    init_settings();
    // First start: the keyboard layout is not selected yet
    if (N_storage.keyboard_layout == HID_MAPPING_NONE) {
        nbgl_useCaseChoice(&ICON_APP_HOME,
                           "Disclaimer",
                           "Backup your passwords before any update: "
                           "\nhttps://passwords.ledger.com\n\nIf not, they "
                           "will be lost.",
                           "Yes, I understand",
                           "No, this is too complicated",
                           startup_callback);
    } else {
        display_home_page();
    }
}

/**
 * @brief Approval choice callback
 *
 * @param[in] confirmed true if the user approved, false if the user refused
 *
 */
static void approval_choice(bool confirmed) {
    app_state.user_approval = confirmed;
    if (confirmed) {
        dispatch();
    } else {
        // The user refused: reset the pending approval and report the
        // cancellation to the host, otherwise it would wait forever for a
        // response (leaving the WebUI stuck with greyed-out buttons).
        io_send_sw(SWO_CONDITIONS_NOT_SATISFIED);
    }
    display_home_page();
}

/**
 * @brief Request user approval
 *
 * @param[in] msg message to display
 *
 */
void ui_request_user_approval(message_pair_t *msg) {
    clear_displayed_password();
    // using errorMessage to store the message to display
    snprintf(&errorMessage[0],
             sizeof(errorMessage),
             "%s %s",
             (char *) PIC(msg->first),
             (char *) PIC(msg->second));
    nbgl_useCaseChoice(&APPROVAL_ICON,
                       &errorMessage[0],
                       NULL,
                       "Approve",
                       "Refuse",
                       approval_choice);
}
