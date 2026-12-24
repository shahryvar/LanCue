#pragma once

#include "corelib/ipc/dispatcher.h"
#include "corelib/ipc/registration.h"

namespace lancue::ipc::handlers {

void registerPreviewHandlers(Dispatcher& dispatcher, const HandlerHooks& hooks);

} // namespace lancue::ipc::handlers
