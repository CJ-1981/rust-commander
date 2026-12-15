cmake_minimum_required(VERSION 3.21)

# Qt 6.10's frameworks are built for macOS 13; without this the app would
# require the macOS version of the machine that built it. (CMake pre-creates
# the variable as empty.)
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 13.0)
endif()

project(rust-commander VERSION 0.4.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Concurrent Svg Network)
qt_standard_project_setup()

# libssh2 (BSD-3-Clause) for SFTP virtual folders.
find_package(libssh2 CONFIG QUIET)
if(TARGET libssh2::libssh2)
    set(LIBSSH2_TARGET libssh2::libssh2)
else()
    find_path(LIBSSH2_INCLUDE_DIR libssh2.h HINTS /opt/homebrew/opt/libssh2/include /usr/local/opt/libssh2/include)
    find_library(LIBSSH2_LIBRARY NAMES ssh2 libssh2 HINTS /opt/homebrew/opt/libssh2/lib /usr/local/opt/libssh2/lib)
    if(NOT LIBSSH2_INCLUDE_DIR OR NOT LIBSSH2_LIBRARY)
        message(FATAL_ERROR "libssh2 not found. Install libssh2 or pass CMAKE_PREFIX_PATH.")
    endif()
    add_library(libssh2_imported UNKNOWN IMPORTED)
    set_target_properties(libssh2_imported PROPERTIES
        IMPORTED_LOCATION "${LIBSSH2_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${LIBSSH2_INCLUDE_DIR}")
    set(LIBSSH2_TARGET libssh2_imported)
endif()

# Vendored zlib and libarchive (static, minimal codecs/backends).
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
add_subdirectory(third_party/zlib EXCLUDE_FROM_ALL)

set(ZLIB_FOUND TRUE CACHE BOOL "" FORCE)
set(ZLIB_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/zlib" "${CMAKE_CURRENT_BINARY_DIR}/third_party/zlib" CACHE PATH "" FORCE)
set(ZLIB_LIBRARY zlibstatic CACHE STRING "" FORCE)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ENABLE_ZLIB ON CACHE BOOL "" FORCE)
set(ENABLE_BZip2 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZMA OFF CACHE BOOL "" FORCE)
set(ENABLE_ZSTD OFF CACHE BOOL "" FORCE)
set(ENABLE_LZ4 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZO OFF CACHE BOOL "" FORCE)
set(ENABLE_LIBB2 OFF CACHE BOOL "" FORCE)
set(ENABLE_OPENSSL OFF CACHE BOOL "" FORCE)
set(ENABLE_NETTLE OFF CACHE BOOL "" FORCE)
set(ENABLE_MBEDTLS OFF CACHE BOOL "" FORCE)
set(ENABLE_CNG OFF CACHE BOOL "" FORCE)
set(ENABLE_ICONV OFF CACHE BOOL "" FORCE)
set(ENABLE_LIBXML2 OFF CACHE BOOL "" FORCE)
set(ENABLE_EXPAT OFF CACHE BOOL "" FORCE)
set(ENABLE_PCREPOSIX OFF CACHE BOOL "" FORCE)
set(ENABLE_PCRE2POSIX OFF CACHE BOOL "" FORCE)
set(ENABLE_ACL OFF CACHE BOOL "" FORCE)
set(ENABLE_XATTR OFF CACHE BOOL "" FORCE)
set(ENABLE_TAR OFF CACHE BOOL "" FORCE)
set(ENABLE_CPIO OFF CACHE BOOL "" FORCE)
set(ENABLE_CAT OFF CACHE BOOL "" FORCE)
set(ENABLE_UNZIP OFF CACHE BOOL "" FORCE)
set(ENABLE_TEST OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(ENABLE_WERROR OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/libarchive EXCLUDE_FROM_ALL)
if(MSVC)
    target_compile_definitions(archive_static PRIVATE HAVE_WCSCPY=1 HAVE_WCSLEN=1)
endif()

# Everything except main() goes into a library, so the tests can use it too.
add_library(app_core STATIC
    src/app/AboutDialog.cpp
    src/app/AboutDialog.h
    src/app/ClipboardHistoryWindow.cpp
    src/app/ClipboardHistoryWindow.h
    src/app/Dialogs.cpp
    src/app/Dialogs.h
    src/app/Icons.cpp
    src/app/Icons.h
    src/app/CommandLine.cpp
    src/app/CommandLine.h
    src/app/CommandPalette.cpp
    src/app/CommandPalette.h
    src/app/CustomizeDialog.cpp
    src/app/CustomizeDialog.h
    src/app/MainWindow.cpp
    src/app/MainWindow.h
    src/app/Settings.cpp
    src/app/Settings.h
    src/app/SettingsDialog.cpp
    src/app/SettingsDialog.h
    src/app/Theme.cpp
    src/app/Theme.h
    src/app/Updater.cpp
    src/app/Updater.h
    src/panels/FileModel.cpp
    src/panels/FlatModel.h
    src/panels/FlatModel.cpp
    src/panels/FileModel.h
    src/panels/FileProxyModel.cpp
    src/panels/FileProxyModel.h
    src/panels/GridProxyModel.cpp
    src/panels/GridProxyModel.h
    src/panels/FileView.cpp
    src/panels/FileView.h
    src/panels/PaneWidget.cpp
    src/panels/PaneWidget.h
    src/panels/SelectGroupDialog.cpp
    src/panels/SelectGroupDialog.h
    src/panels/PathBar.cpp
    src/panels/PathBar.h
    src/panels/TabBar.cpp
    src/panels/TabBar.h
    src/ops/Archives.cpp
    src/ops/Archives.h
    src/ops/Clipboard.cpp
    src/ops/Clipboard.h
    src/ops/ClipboardHistory.cpp
    src/ops/ClipboardHistory.h
    src/ops/FileBasket.cpp
    src/ops/FileBasket.h
    src/ops/FileOps.cpp
    src/ops/FileOps.h
    src/ops/OperationRunner.cpp
    src/ops/OperationRunner.h
    src/ops/OperationsWindow.cpp
    src/ops/OperationsWindow.h
    src/ops/Shell.cpp
    src/ops/Shell.h
    src/ops/Sftp.cpp
    src/ops/Sftp.h
    src/ops/Thumbnails.cpp
    src/ops/Thumbnails.h
    src/ops/UndoJournal.cpp
    src/ops/UndoJournal.h
    src/viewer/HexModel.cpp
    src/viewer/HexModel.h
    src/viewer/HexWindow.cpp
    src/viewer/HexWindow.h
    src/viewer/Highlighter.cpp
    src/viewer/Highlighter.h
    src/viewer/NumberedTextEdit.cpp
    src/viewer/NumberedTextEdit.h
    src/viewer/PreviewPane.cpp
    src/viewer/PreviewPane.h
    src/viewer/ImageViewerWindow.cpp
    src/viewer/ImageViewerWindow.h
    src/viewer/ViewerWindow.cpp
    src/viewer/ViewerWindow.h
    src/tools/Checksums.cpp
    src/tools/Checksums.h
    src/tools/ChecksumWindow.cpp
    src/tools/ChecksumWindow.h
    src/tools/CompareWindow.cpp
    src/tools/CompareWindow.h
    src/tools/FolderCompare.cpp
    src/tools/FolderCompare.h
    src/tools/FolderCompareWindow.cpp
    src/tools/FolderCompareWindow.h
    src/tools/LineDiff.cpp
    src/tools/LineDiff.h
    src/tools/DuplicateFinder.cpp
    src/tools/DuplicateFinder.h
    src/tools/DuplicatesWindow.cpp
    src/tools/DuplicatesWindow.h
    src/tools/FileSearch.cpp
    src/tools/FileSearch.h
    src/tools/MultiRenameWindow.cpp
    src/tools/MultiRenameWindow.h
    src/tools/PropertiesWindow.cpp
    src/tools/PropertiesWindow.h
    src/tools/SearchWindow.cpp
    src/tools/SearchWindow.h
    src/tools/RenameRules.cpp
    src/tools/RenameRules.h
    src/terminal/TerminalBackend.cpp
    src/terminal/TerminalBackend.h
    src/terminal/TerminalWidget.cpp
    src/terminal/TerminalWidget.h
)

if(WIN32)
    target_sources(app_core PRIVATE
        src/terminal/WinTerminalBackend.cpp
        src/terminal/WinTerminalBackend.h
    )
else()
    target_sources(app_core PRIVATE
        src/terminal/PtyBackend.cpp
        src/terminal/PtyBackend.h
    )
endif()

if(APPLE)
    target_sources(app_core PRIVATE
        src/tools/SpotlightSearch.cpp
        src/tools/SpotlightSearch.h
    )
endif()
target_link_libraries(app_core PUBLIC Qt6::Widgets Qt6::Concurrent Qt6::Svg Qt6::Network archive_static zlibstatic ${LIBSSH2_TARGET})
target_include_directories(app_core PUBLIC src third_party/libarchive/libarchive)
target_compile_definitions(app_core PUBLIC LIBARCHIVE_STATIC)
target_compile_definitions(app_core PUBLIC APP_VERSION="${PROJECT_VERSION}")

# The icons and the license texts, compiled into the app as ":/icons/<name>.svg".
# The files are listed in the .qrc file, and are handed to qt_add_resources from
# there rather than given to it as that one file: the resources sit in a static
# library, and the linker keeps of a static library only what is referred to.
# qt_add_resources adds what refers to these.
file(READ resources/resources.qrc resource_list)
string(REGEX MATCHALL "<file>[^<]*</file>" resource_entries "${resource_list}")
list(TRANSFORM resource_entries REPLACE "^<file>(.*)</file>$" "\\1")
list(TRANSFORM resource_entries PREPEND "resources/")  # the paths in the file are relative to it
qt_add_resources(app_core resources PREFIX "/" BASE resources FILES ${resource_entries})

if(WIN32)
    # No console window behind the app on Windows.
    qt_add_executable(rust-commander WIN32 src/main.cpp)
else()
    qt_add_executable(rust-commander src/main.cpp)
endif()
target_link_libraries(rust-commander PRIVATE app_core)

if(APPLE)
    # The app icon, generated from the PNG in resources/ at configure time.
    set(iconset "${CMAKE_CURRENT_BINARY_DIR}/AppIcon.iconset")
    file(MAKE_DIRECTORY "${iconset}")
    foreach(size 16 32 128 256 512)
        math(EXPR double "${size} * 2")
        execute_process(
            COMMAND sips -s format png -z ${size} ${size}
                    "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png"
                    --out "${iconset}/icon_${size}x${size}.png"
            OUTPUT_QUIET ERROR_QUIET)
        execute_process(
            COMMAND sips -s format png -z ${double} ${double}
                    "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png"
                    --out "${iconset}/icon_${size}x${size}@2x.png"
            OUTPUT_QUIET ERROR_QUIET)
    endforeach()
    execute_process(
        COMMAND iconutil -c icns "${iconset}" -o "${CMAKE_CURRENT_BINARY_DIR}/AppIcon.icns"
        OUTPUT_QUIET ERROR_QUIET)

    set_target_properties(rust-commander PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist")
    target_sources(rust-commander PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/AppIcon.icns")
    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/AppIcon.icns" PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources)
endif()

# The tests run on the "offscreen" platform, so they need no display.
include(CTest)
# A test that hangs must not hold up a build.
set(CTEST_TEST_TIMEOUT 60)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    set(APP_TESTS filemodel flatmodel fileview fileops shell operationrunner pathbar panewidget mainwindow viewer previewpane
                  multirename duplicates checksum clipboard cliphist filesearch compare dialogs commandline archives
                  operationswindow thumbnails imageviewer undojournal foldercompare hex sftp filebasket
                  terminal_backend terminal_widget settings)
    if(APPLE)
        list(APPEND APP_TESTS spotlightsearch)
    endif()
    foreach(test IN LISTS APP_TESTS)
        add_executable(test_${test} tests/${test}.cpp)
        target_link_libraries(test_${test} PRIVATE app_core Qt6::Test)
        add_test(NAME ${test} COMMAND test_${test})
        set_tests_properties(${test} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endforeach()
    set_tests_properties(fileops PROPERTIES RUN_SERIAL TRUE)
endif()
