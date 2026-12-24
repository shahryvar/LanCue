#include "ipc/handlers/preview_handlers.h"

#include "corelib/ipc/message_types.h"

namespace lancue::ipc::handlers {

void registerPreviewHandlers(Dispatcher& dispatcher, const HandlerHooks& hooks) {
    auto make = [&hooks](const char* type, const char* what) {
        return [&hooks, type, what](const Message&, Dispatcher::ReplyCallback reply) {
            if (hooks.requestPreview) {
                hooks.requestPreview(QString::fromLatin1(what));
            }
            Message message;
            message.type = kAck;
            message.payload = {{"acknowledged", type}};
            reply(std::move(message));
        };
    };
    dispatcher.registerHandler(kPreviewToast, make(kPreviewToast, "toast"));
    dispatcher.registerHandler(kPreviewFollower, make(kPreviewFollower, "follower"));
}

} // namespace lancue::ipc::handlers
