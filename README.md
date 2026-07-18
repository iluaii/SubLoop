# SubLoop

A local, private subscription tracker. Your bank data and subscription list
never leave your computer — no account, no cloud sync, no server.

## Features

- Import bank statement CSVs and auto-detect recurring charges (monthly,
  quarterly, yearly) by matching description + amount + currency across
  transactions with consistent gaps between them
- Add subscriptions manually with name, amount, currency, purchase date and
  duration
- Custom categories (right-click a tab to rename/delete), with filters by
  category, days remaining, and price range
- Desktop notifications 10, 5, and 1 day before a subscription renews
- Optional autostart (so reminders still fire even if you don't open the app)
- Dark/light theme, Russian/English UI, per-user configurable date format and
  default currency
- Export/import your data as a single SQLite file; delete everything with one
  confirmed action

## Building from source

Requires [CMake](https://cmake.org/) 3.16+ and [Qt](https://www.qt.io/) 6
(Widgets, Sql, Svg modules).

### Linux / macOS

```sh
./scripts/build.sh          # configure + build (Release)
./scripts/build.sh --tests  # ...and run the test suite
```

The binary ends up at `build/SubLoop`.

To install it into your app menu (Linux, no sudo — everything goes under
`~/.local`):

```sh
./scripts/install.sh    # build if needed, then install
./scripts/uninstall.sh  # remove it again
```

### Windows

From a shell with `cmake` and Qt's tools on `PATH` (e.g. a Qt command
prompt, or after installing Qt with "Add to PATH"):

```powershell
.\scripts\build.ps1
```

This also runs `windeployqt` so the resulting `build\Release\SubLoop.exe`
carries its own Qt runtime and doesn't require Qt to be installed on the
machine it runs on.

To install it (no admin rights — everything goes under your user profile,
plus a Start Menu shortcut):

```powershell
.\scripts\install.ps1    # build if needed, then install
.\scripts\uninstall.ps1  # remove it again
```

### Manual build (any platform)

```sh
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

## Prebuilt binaries

Every push builds and tests SubLoop on Linux, Windows, and macOS via GitHub
Actions (see `.github/workflows/build.yml`); download the artifacts from a
workflow run under the repo's **Actions** tab.

## Data location

SubLoop stores its SQLite database in the OS's standard app-data directory
(e.g. `~/.local/share/SubLoop/SubLoop/subloop.db` on Linux,
`%APPDATA%\SubLoop\SubLoop` on Windows, `~/Library/Application Support/SubLoop/SubLoop`
on macOS) — never in the project directory, so it survives rebuilds and works
the same whether launched manually or via autostart.

## Debug mode

Click the version number in the side menu five times to reveal a debug menu
(a wrench icon appears in the top bar) with tools for testing reminders
without waiting on the calendar: simulate a different "today," fire a test
notification, or force an immediate reminder check.
