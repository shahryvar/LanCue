# lancue-settings: the settings window. UI only, no business logic (§2.1).
# The tray icon is NOT here: this process exits when its window closes, so
# the tray lives in lancue-core (TrayFeature) and starts this executable.
#
# A GUI-subsystem app on Windows (no console window when the tray launches
# it). The macOS bundle switch belongs to Phase 12 packaging.

find_package(Qt6 CONFIG REQUIRED COMPONENTS Widgets Network)

add_executable(lancue-settings
    src/main.cpp
    src/app/activation.cpp
    src/app/settings_client.cpp
    src/app/core_process.cpp
    src/app/view_context.cpp
    src/app/view_strings.cpp
    src/settings_window/settings_window.cpp
    src/settings_window/rail.cpp
    src/settings_window/header_bar.cpp
    src/settings_window/page_registry.cpp
    src/settings_window/controls/segmented.cpp
    src/settings_window/controls/justified_label.cpp
    src/settings_window/controls/setting_row.cpp
    src/settings_window/tabs/general_tab.cpp
    src/settings_window/control_registry.cpp
    src/settings_window/navigation_controller.cpp
    src/settings_window/overlay_flyout.cpp
    src/settings_window/controls/action_button.cpp
    src/settings_window/controls/toggle.cpp
    src/settings_window/search_box.cpp
    src/settings_window/search_index.cpp
    src/settings_window/search_results.cpp
    src/settings_window/controls/icon_button.cpp
    src/settings_window/controls/breadcrumb.cpp
    src/settings_window/attention_strip.cpp
    src/settings_window/controls/slider_control.cpp
    src/settings_window/controls/position_picker.cpp
    src/settings_window/controls/swatch_row.cpp
    src/settings_window/controls/hotkey_edit.cpp
    src/settings_window/tabs/notifications_tab.cpp
    src/settings_window/tabs/cursor_tab.cpp
    src/settings_window/tabs/layouts_tab.cpp
    src/settings_window/tabs/shortcuts_tab.cpp
    src/settings_window/tabs/about_tab.cpp
    src/settings_window/tabs/overview_tab.cpp
    src/settings_window/title_bar.cpp
    src/settings_window/controls/menu_row.cpp
    src/settings_window/controls/info_banner.cpp
    src/settings_window/controls/code_block.cpp
    # Q_OBJECT headers listed explicitly for AUTOMOC (same reason as in
    # core-lib/CMakeLists.txt).
    src/app/activation.h
    src/app/settings_client.h
    src/app/view_context.h
    src/settings_window/settings_window.h
    src/settings_window/rail.h
    src/settings_window/header_bar.h
    src/settings_window/controls/segmented.h
    src/settings_window/controls/setting_row.h
    src/settings_window/control_registry.h
    src/settings_window/navigation_controller.h
    src/settings_window/overlay_flyout.h
    src/settings_window/controls/action_button.h
    src/settings_window/controls/toggle.h
    src/settings_window/search_box.h
    src/settings_window/search_results.h
    src/settings_window/controls/icon_button.h
    src/settings_window/controls/breadcrumb.h
    src/settings_window/attention_strip.h
    src/settings_window/controls/slider_control.h
    src/settings_window/controls/position_picker.h
    src/settings_window/controls/swatch_row.h
    src/settings_window/controls/hotkey_edit.h
    src/settings_window/title_bar.h
    src/settings_window/controls/menu_row.h
    src/settings_window/controls/info_banner.h
    src/settings_window/controls/code_block.h
    # Embedded UI fonts, same file lancue-core embeds (see fonts.qrc).
    ${CMAKE_SOURCE_DIR}/resources/fonts/fonts.qrc
)

target_include_directories(lancue-settings PRIVATE src)

# The GitHub address shown on Settings > General > Updates. Empty: the row is
# disabled. Set with -DLANCUE_REPOSITORY_URL=https://github.com/<owner>/<repo>
set(LANCUE_REPOSITORY_URL "" CACHE STRING "Repository address for the Updates page")
set(LANCUE_VERSION "" CACHE STRING "Version shown in the settings window (empty: development build)")
if(LANCUE_REPOSITORY_URL)
    target_compile_definitions(lancue-settings PRIVATE LANCUE_REPOSITORY_URL="${LANCUE_REPOSITORY_URL}")
endif()
if(LANCUE_VERSION)
    target_compile_definitions(lancue-settings PRIVATE LANCUE_VERSION="${LANCUE_VERSION}")
endif()

target_link_libraries(lancue-settings
    PRIVATE
        core-lib
        lancue-ui
        Qt6::Widgets
        Qt6::Network
)

set_target_properties(lancue-settings PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${LANCUE_RUNTIME_DIR}")

if(WIN32)
    set_target_properties(lancue-settings PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Widgets apps need the "platforms" plugin at runtime (see cmake/qt-deploy-platform-plugin.cmake
# for why vcpkg doesn't put it there automatically).
lancue_deploy_qt_platform_plugin(lancue-settings)
