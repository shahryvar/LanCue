#pragma once

#include "corelib/ipc/dispatcher.h"
#include "corelib/ipc/registration.h"
#include "corelib/settings/settings_manager.h"

namespace lancue::ipc::handlers {

void registerSetHotkeyHandler(Dispatcher& dispatcher, settings::SettingsManager& settingsManager,
                              const HandlerHooks& hooks);

} // namespace lancue::ipc::handlers
