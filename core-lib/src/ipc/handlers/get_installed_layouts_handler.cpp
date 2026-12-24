#include "ipc/handlers/get_installed_layouts_handler.h"

#include "corelib/ipc/message_types.h"
#include "corelib/platform/installed_layouts.h"

namespace lancue::ipc::handlers {

void registerGetInstalledLayoutsHandler(Dispatcher& dispatcher) {
    dispatcher.registerHandler(kGetInstalledLayouts, [](const Message&, Dispatcher::ReplyCallback reply) {
        nlohmann::json layouts = nlohmann::json::array();
        for (const QString& id : platform::installedKeyboardLayouts()) {
            layouts.push_back(id.toStdString());
        }
        Message message;
        message.type = kAck;
        message.payload = {{"layouts", std::move(layouts)}};
        reply(std::move(message));
    });
}

} // namespace lancue::ipc::handlers
