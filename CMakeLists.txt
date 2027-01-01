cmake_minimum_required(VERSION 3.21)

project(QDebi
    VERSION 0.1.0
    DESCRIPTION "Qt 6 QML Debian (.deb) package installer"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    QuickControls2
    Concurrent
    Test
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBARCHIVE REQUIRED IMPORTED_TARGET libarchive)

qt_standard_project_setup()
if(Qt6_VERSION VERSION_GREATER_EQUAL "6.8.0")
    qt_policy(SET QTP0004 NEW)
endif()

# Core static library shared by the application and unit tests
add_library(qdebi_core STATIC
    src/core/AppInfo.h
    src/core/AppInfo.cpp
    src/core/PackageMetadata.h
    src/core/ControlFileParser.h
    src/core/ControlFileParser.cpp
    src/core/DebArchiveReader.h
    src/core/DebArchiveReader.cpp
    src/core/PackageStatus.h
    src/core/IPackageBackend.h
    src/core/AptOutputParser.h
    src/core/AptOutputParser.cpp
    src/core/AptCliBackend.h
    src/core/AptCliBackend.cpp
    src/core/MockPackageBackend.h
    src/core/MockPackageBackend.cpp
    src/models/FileListModel.h
    src/models/FileListModel.cpp
    src/models/DependencyModel.h
    src/models/DependencyModel.cpp
    src/controller/PackageController.h
    src/controller/PackageController.cpp
)

target_include_directories(qdebi_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(qdebi_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Concurrent
        PkgConfig::LIBARCHIVE
)

set(QDEBI_VERSION "" CACHE STRING "Override application version string")
if(QDEBI_VERSION STREQUAL "")
    set(QDEBI_VERSION "${PROJECT_VERSION}")
endif()

target_compile_definitions(qdebi_core
    PUBLIC
        QDEBI_VERSION_STRING="${QDEBI_VERSION}"
)

# Main Qt 6 Quick / QML executable
qt_add_executable(qdebi
    src/main.cpp
)

qt_add_qml_module(qdebi
    URI QDebi
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/EmptyDropZone.qml
        qml/components/PackageHeader.qml
        qml/components/StatusBanner.qml
        qml/components/DescriptionTab.qml
        qml/components/DetailsTab.qml
        qml/components/FilesTab.qml
        qml/components/DependencyDialog.qml
        qml/components/ProgressBarSection.qml
        qml/components/ErrorLogPanel.qml
)

qt_add_resources(qdebi "qdebi_icons"
    PREFIX "/"
    FILES
        data/icons/qdebi.svg
)

target_link_libraries(qdebi
    PRIVATE
        qdebi_core
        Qt6::Widgets
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)

include(GNUInstallDirs)
install(TARGETS qdebi
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES data/qdebi.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES data/icons/qdebi.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
