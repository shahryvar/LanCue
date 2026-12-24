#include "ipc/handlers/set_behavior_handlers.h"

#include "corelib/ipc/message_types.h"
#include "corelib/logging/logger.h"
#include "corelib/ui/behavior_options.h"

namespace lancue::ipc::handlers {

namespace {

Message errorReply(const std::string& reason) {
    Message message;
    message.type = kError;
    message.payload = {{"reason", reason}};
    return message;
}

Message ackReply(const char* type) {
    Message message;
    message.type = kAck;
    message.payload = {{"acknowledged", type}};
    return message;
}

} // namespace

void registerSetBehaviorHandlers(Dispatcher& dispatcher, settings::SettingsManager& settingsManager) {
    dispatcher.registerHandler(kSetCloseAction, [&settingsManager](const Message& request, Dispatcher::ReplyCallback reply) {
        if (!request.payload.contains("action") || !request.payload["action"].is_string()) {
            reply(errorReply("SetCloseAction requires a string 'action' field"));
            return;
        }
        const QString code = QString::fromStdString(request.payload["action"].get<std::string>());
        // Compare the normalized form so "TRAY" is accepted and "exit" is not.
        if (ui::toCode(ui::closeActionFromCode(code, ui::CloseAction::Tray)).compare(code, Qt::CaseInsensitive) != 0) {
            reply(errorReply("SetCloseAction: unrecognized action '" + code.toStdString() + "' (expected tray or quit)"));
            return;
        }
        logInfo(QStringLiteral("SetCloseAction request received: %1").arg(code));
        settingsManager.setCloseAction(code.toLower());
        reply(ackReply(kSetCloseAction));
    });

    dispatcher.registerHandler(
        kSetUpdateCheckInterval, [&settingsManager](const Message& request, Dispatcher::ReplyCallback reply) {
            if (!request.payload.contains("interval") || !request.payload["interval"].is_string()) {
                reply(errorReply("SetUpdateCheckInterval requires a string 'interval' field"));
                return;
            }
            const QString code = QString::fromStdString(request.payload["interval"].get<std::string>());
            if (ui::toCode(ui::updateIntervalFromCode(code, ui::UpdateCheckInterval::Weekly)).compare(code, Qt::CaseInsensitive) != 0) {
                reply(errorReply("SetUpdateCheckInterval: unrecognized interval '" + code.toStdString() +
                                 "' (expected never, daily, weekly or monthly)"));
                return;
            }
            logInfo(QStringLiteral("SetUpdateCheckInterval request received: %1").arg(code));
            settingsManager.setUpdateCheckInterval(code.toLower());
            reply(ackReply(kSetUpdateCheckInterval));
        });

    dispatcher.registerHandler(
        kSetUpdateAutoInstall, [&settingsManager](const Message& request, Dispatcher::ReplyCallback reply) {
            if (!request.payload.contains("enabled") || !request.payload["enabled"].is_boolean()) {
                reply(errorReply("SetUpdateAutoInstall requires a boolean 'enabled' field"));
                return;
            }
            const bool enabled = request.payload["enabled"].get<bool>();
            logInfo(QStringLiteral("SetUpdateAutoInstall request received: %1").arg(enabled));
            settingsManager.setUpdateAutoInstall(enabled);
            reply(ackReply(kSetUpdateAutoInstall));
        });
}

} // namespace lancue::ipc::handlers
