cmake_minimum_required(VERSION 3.16)

project(ProjectMinimal VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(SQLite3 REQUIRED)

qt_standard_project_setup()

qt_add_executable(project-minimal
    src/main.cpp

    src/database/DatabaseManager.cpp
        src/database/CallHistory.cpp
    src/database/Messages.cpp
    src/database/Settings.cpp
    src/database/DatabaseManager.h
)

qt_add_qml_module(project-minimal
    URI ProjectMinimal
    VERSION 1.0

    QML_FILES
        qml/Main.qml
        qml/HomePage.qml
        qml/AppPage.qml

        qml/pages/PhonePage.qml
        qml/pages/MessagesPage.qml
        qml/pages/ContactsPage.qml
        qml/pages/MapsPage.qml
        qml/pages/MusicPage.qml
        qml/pages/SettingsPage.qml
)

qt_add_resources(project-minimal projectminimal_fonts
    PREFIX "/fonts"
    FILES
        assets/fonts/Ubuntu[wdth,wght].ttf
        assets/fonts/Ubuntu-Italic[wdth,wght].ttf
        assets/fonts/UbuntuMono[wght].ttf
        assets/fonts/UbuntuMono-Italic[wght].ttf
        assets/fonts/UbuntuSans[wdth,wght].ttf
        assets/fonts/UbuntuSans-Italic[wdth,wght].ttf
        assets/fonts/UbuntuSansMono[wght].ttf
        assets/fonts/UbuntuSansMono-Italic[wght].ttf
)

target_link_libraries(project-minimal
    PRIVATE
        Qt6::Quick
        SQLite::SQLite3
)


include(CTest)
if(BUILD_TESTING)
    add_executable(database-manager-smoke
        tests/DatabaseManagerSmoke.cpp
        src/database/DatabaseManager.cpp
        src/database/CallHistory.cpp
    src/database/Messages.cpp
    src/database/Settings.cpp
        src/database/DatabaseManager.h
    )
    target_link_libraries(database-manager-smoke PRIVATE Qt6::Core SQLite::SQLite3)
    add_test(NAME database-manager-smoke COMMAND database-manager-smoke)
endif()
install(TARGETS project-minimal RUNTIME DESTINATION bin)
install(FILES README.md CHANGELOG.md DESTINATION .)
set(CPACK_PACKAGE_NAME "ProjectMinimal")
set(CPACK_PACKAGE_VERSION "0.0.1")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Minimal mobile-style desktop shell prototype")
set(CPACK_PACKAGE_FILE_NAME "ProjectMinimal-0.0.1-Testing-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_GENERATOR "TGZ")
include(CPack)
