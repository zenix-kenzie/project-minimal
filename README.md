# Project Minimal

**Version:** 0.0.1-Testing

Project Minimal is an early Qt Quick shell prototype with a dark, phone-inspired interface. This testing release targets Linux desktop use.

## What works in this release

- Home screen navigation between the included pages.
- Contacts: add, list, and delete contacts stored in a local SQLite database. Names are required; phone number and email are optional.
- Call History: add, list, and delete local test records. The screen does not place real calls.
- Database migrations for new and previously created app databases.

Messages, Maps, Music, and Settings are preview screens. They do not connect to messaging, maps, audio playback, or persistent preferences in this release. Real telephony is not available.

## Build requirements

- Linux x86-64 (tested in Ubuntu 24.04 under WSL).
- CMake 3.16 or newer and a C++17 compiler.
- Qt 6.5 or newer with Qt Quick and Qt Quick Controls development/runtime modules.
- SQLite 3 development files.

On Ubuntu, install the build tools and Qt/SQLite development packages available for your release, then configure and build:

    sudo apt update
    sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-declarative-dev qt6-declarative-dev-tools libsqlite3-dev
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j2

If the app reports a missing QML module on launch, install the matching Qt 6 QML runtime module from your distribution (for example, Qt Quick Controls).

## Run and check

    ./build/project-minimal
    ctest --test-dir build --output-on-failure

The database is created in the operating system's per-user application data directory. On Linux, this is normally under ~/.local/share/ProjectMinimal/Project Minimal/.

## Create the Linux testing package

    cpack --config build/CPackConfig.cmake -B dist

This produces dist/ProjectMinimal-0.0.1-Testing-x86_64.tar.gz. Extract it and run ProjectMinimal-0.0.1-Testing-x86_64/bin/project-minimal. The tarball contains the app executable and uses Qt runtime libraries installed on the target; it is not a self-contained bundle.

## Testing scope

The included database smoke test covers initialization, contact insertion and reading, blank-name validation, call history and message insertion/reading/deletion, blank-input validation, settings persistence, and reopening the database. For a UI smoke check, launch the app, add and remove a contact, local call-history entry, and demo message, then toggle the clock preference and confirm Home updates after navigating back and restarting.
