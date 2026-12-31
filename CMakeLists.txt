cmake_minimum_required(VERSION 3.21)
project(WaveFonts VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Network Concurrent Qml Quick QuickControls2)

add_library(wavefonts_core STATIC
    src/app/AppSettings.h
    src/app/AppSettings.cpp
    src/core/FontEntry.h
    src/core/Util.h
    src/core/CatalogService.h
    src/core/CatalogService.cpp
    src/core/FontAssets.h
    src/core/FontAssets.cpp
    src/core/Installer.h
    src/core/Installer.cpp
    src/fonts/GlyphRenderer.h
    src/fonts/GlyphRenderer.cpp
    src/fonts/PreviewImageProvider.h
    src/fonts/PreviewImageProvider.cpp
    src/fonts/FontInspector.h
    src/fonts/FontInspector.cpp
    src/models/FontCatalogModel.h
    src/models/FontCatalogModel.cpp
    src/models/FontFilterProxy.h
    src/models/FontFilterProxy.cpp
)

target_include_directories(wavefonts_core PUBLIC src)
target_link_libraries(wavefonts_core PUBLIC Qt6::Core Qt6::Gui Qt6::Network Qt6::Concurrent Qt6::Quick)

add_executable(wavefonts src/main.cpp)
include(CTest)
if(BUILD_TESTING)
    add_executable(wavefonts_tests tests/core.cpp)
    target_link_libraries(wavefonts_tests PRIVATE wavefonts_core)
    add_test(NAME core COMMAND wavefonts_tests)
    set_tests_properties(core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

qt_add_resources(wavefonts "qml_resources"
    PREFIX "/"
    FILES
        qml/qmldir
        qml/Theme.qml
        qml/Preview.qml
        qml/Main.qml
        qml/Library.qml
        qml/LibraryActions.qml
        qml/ComparePage.qml
        qml/SystemPage.qml
        qml/Sidebar.qml
        qml/DiscoverPage.qml
        qml/FontCard.qml
        qml/FontDetail.qml
        qml/PreviewLine.qml
        qml/CoverageRow.qml
        qml/Badge.qml
        qml/InstalledPage.qml
        qml/StatusBar.qml
        qml/SelectionBar.qml
        data/wavefonts.svg
)

target_link_libraries(wavefonts PRIVATE
    wavefonts_core Qt6::Qml Qt6::QuickControls2
)

target_compile_definitions(wavefonts_core PUBLIC
    WAVEFONTS_VERSION="${PROJECT_VERSION}"
)

install(TARGETS wavefonts RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/wavefonts.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/wavefonts.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/wavefonts)
