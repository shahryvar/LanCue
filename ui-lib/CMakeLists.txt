# lancue-ui: QtGui-dependent code shared by the GUI executables (lancue-core's
# toast/follower/tray and lancue-settings): font loading, the theme resolver,
# and painted icons. core-lib stays QtGui-free on purpose (lancue-cli links
# it), so anything that needs QFontDatabase, QColor or QPainter lives here.
#
# Embedded resources (fonts.qrc) are NOT part of this library: a Qt resource
# in a static library is dropped by the linker unless an initializer is
# forced in, so each executable adds resources/fonts/fonts.qrc itself.

find_package(Qt6 CONFIG REQUIRED COMPONENTS Core Gui Widgets)

# Compositor backdrop (glass): a real implementation on Windows, a stub that
# says "none" elsewhere until Phase 10 adds macOS and KDE.
if(WIN32)
    set(LANCUE_GLASS_SOURCE src/glass_windows.cpp)
else()
    set(LANCUE_GLASS_SOURCE src/glass_stub.cpp)
endif()

# Keeps the toast and the cursor label out of screenshots: the OS's own
# switch on Windows and macOS, nothing on Linux.
if(WIN32)
    set(LANCUE_CAPTURE_SOURCE src/capture_exclusion_windows.cpp)
elseif(APPLE)
    set(LANCUE_CAPTURE_SOURCE src/capture_exclusion_macos.cpp)
else()
    set(LANCUE_CAPTURE_SOURCE src/capture_exclusion_stub.cpp)
endif()

add_library(lancue-ui STATIC
    src/fonts.cpp
    src/theme.cpp
    src/icons.cpp
    src/app_icon.cpp
    ${LANCUE_GLASS_SOURCE}
    ${LANCUE_CAPTURE_SOURCE}
    src/capture_exclusion_common.cpp
    # Q_OBJECT header listed explicitly for AUTOMOC, same reason as the
    # ones in core-lib/CMakeLists.txt.
    include/lancueui/theme.h
)

target_include_directories(lancue-ui
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WIN32)
    target_link_libraries(lancue-ui PRIVATE dwmapi)
endif()

target_link_libraries(lancue-ui
    PUBLIC
        core-lib
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
)
