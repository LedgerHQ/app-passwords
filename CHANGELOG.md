# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.5.2] - Unreleased

### Change

- The application is built with CMake and the SDK presets.
- The settings show "(c) 2026 Ledger SAS" as the copyright.
- The author and the copyright holder are set by the `ledger_app()` `AUTHOR` and `COPYRIGHT` arguments; the copyright year is the year of the last commit.

## [1.5.1] - 2026-11-26

### Change

- On touchscreen devices, the slices list always opens on its first page.

## [1.5.0] - 2026-11-24

### Add

- "Alphabetical order" setting, next to "Press enter": the passwords list is sorted by nickname,
  ignoring case, instead of by creation order (the default).
- Beyond 20 passwords, the passwords list is split into slices of 15, each opening its own list and
  labelled with its first and last nicknames when sorted, with its positions otherwise.

### Change

- The actions menu lists "Type a password" and "Show a password" before "Create a new password".

## [1.4.2] - 2026-10-22

### Fix

- Out-of-bounds read when initializing the storage.
- Web UI: dependencies updated for the advisories reported by Dependabot.

## [1.4.1] - 2026-10-13

### Fix

- Corrected the CodeQL findings.

## [1.4.0] - 2026-10-08

### Add

- German QWERTZ host keyboard layout.
- New passwords contain at least one special character when special characters are enabled, and
  at least one of `-`, `_` or space when separators are enabled (generation version 1). Existing
  passwords, and passwords restored from an existing backup, do not change.
- Password length setting: 8, 12, 16, 20, 24, 32, 48 or 64 characters, or a 4 or 6-digit PIN
  (numbers only), recorded with each new password (20 by default). Existing passwords keep their 20
  characters.
- `GET_APP_CONFIG` returns the generation version as a 7th byte.
- Web UI: backups record the generation `version` and the password `length` of each entry. Restoring
  entries created with version 1.4.0 or later on an older app is refused with an explicit message.

### Change

- Settings are grouped into "Character types", "Password length" and "Host keyboard" entries, each
  opening its own page, next to the "Press enter" switch. The same layout on Nano and touch screens.

### Fix

- New passwords draw each character uniformly (generation version 1). Existing passwords keep the
  previous draw, which slightly favours some characters.
- At least one of letters, numbers or special characters stays enabled in the settings: separators
  alone give passwords that are easy to guess, or always the same.
  Existing passwords are kept, and the Web UI lists them with a warning on backup and restore.
- Restoring a password list refuses nicknames that are empty or not printable ASCII: such a
  nickname could not be retyped on the device to get the same password back.
- Touch functional tests: choosing an entry waits for the next page instead of a fixed delay.

## [1.3.6] - 2026-09-25

### Fix

- Fix Cerberus issues

## [1.3.5] - 2026-09-14

### Fix

- Fix Cerberus issues

### Change

- Restoring a backup now requires nicknames to be printable ASCII only, and under 20 characters.
  A hand-edited backup with accented or other non-ASCII nicknames is refused with an explicit
  error instead of being stored with a wrong byte length, which corrupted the following entries.

## [1.3.4] - 2026-09-04

### Change

- SDK bump

## [1.3.3] - 2026-06-19

### Fix

- Restore no longer corrupts password lists larger than ~255 bytes.
- Refusing a Backup/Restore on the device now answers the host (0x6985) instead of
  leaving it waiting, which froze the Web UI with greyed-out buttons.
- Demo passwords from the developer `POPULATE` build are seeded only once (on first storage initialization).
- Use correct `printf` format specifiers for `size_t` values (CodeQL).

### Change

- Rebuild the backup Web UI on Vite + React 18 with Ledger's lumen design system; built with pnpm on Node 22.
- Publish the Web UI through GitHub's native Pages workflow.
- Reword the device confirmation prompts for the Backup/Restore actions.
- Web UI: save the backup through the browser's native save dialog
- Web UI: drop the (constant) storage-size row from the device card.
- Web UI: show an informational notice (not an error) when a Backup/Restore is refused on the device.
- Only compile the test APDU handler when built with `TESTING=1`, so production builds contain no test code.

### Add

- Unit tests for the metadata write offset and capacity limits
- ragger tests for the backup/restore confirmation screens.
- ragger test checking that showing a password located beyond the first list page selects the right entry on touch devices.

## [1.3.2] - 2026-06-05

### Fix

- Fix selecting a password beyond the first one in the list (no more crash on Nano).
- AZERTY layout: third-level characters (`# @ [ \ ] ^ \` { | } ~`) are now typed
  using AltGr (Right Alt) instead of Left Alt, so they map to the correct
  characters on AZERTY hosts.

## [1.3.1] - 2026-06-01

### Fix

- Reject password creation when the chosen nickname is already in use.
- Hide actions that require existing passwords from the main menu when the
  database is empty (only "Create a new password" is exposed in that case).
- Settings switches on the second page (separators, special characters, "press
  enter") no longer display a stale value after toggling and re-entering the
  settings.

### Change

- Reorder the main menu so "Create a new password" appears first.
- WUI deployment workflow: replace the third-party `borales/actions-yarn`
  action with native `yarn` steps, enable yarn dependency caching via
  `setup-node`, and set least-privilege `GITHUB_TOKEN` permissions.
- Pin the `passwords.ledger.com` custom domain in the deploy step (`cname`)
  so it survives every GitHub Pages publish.

### Add

- Functional tests support Nano S+ / Nano X (Ragger button-based navigator).
- Unit tests for the new `nickname_exists` check.

## [1.3.0] - 2025-09-11

### Change

- Realign App to the latest SDK and nbgl API
- Remove Nanos support
- Port to full Standard App framework
- Add Flex support
- Add Apex_p support
- Use NBGL on Nano

## [1.2.1] - 2025-07-24

### Change

- Adapt WUI to new DNS
- Update ragger tests after deprecation of `Firmware`
- Compatibility with io_revamp

### Add

- Startup disclaimer on Stax
- CNAME file so that GitHub correctly sets the `passwords.ledger.com` DNS of the WUI tool

## [1.2.0] - 2024-03-13

### Fix

- Bug #38: some applications were randomly lowering capital characters, leading passwords containing
  capital characters to be almost always wrong.

### Change

- Move to standard app framework

### Add

- Integrate WUI backup/restore tool inside the app repository

## [1.1.2] - 2023-10-12 (Stax only)

### Fix

- Updated porting to Stax SDK evolutions

## [1.1.1] - 2023-04-25 (Stax only)

### Fix

- Derivation path changed, from `44'/1` to `5265220'`

## [1.1.0] - 2023-04-12 (Stax only)

### Add

- Stax porting

## [1.0.2] - 2022-03-02

Original Passwords application
