#include "ipc/handlers/set_hotkey_handler.h"

#include "corelib/ipc/message_types.h"
#include "corelib/logging/logger.h"
#include "corelib/ui/hotkey_rules.h"

namespace lancue::ipc::handlers {

// Payload carries the two raw Qt enum ints, not a HotkeyCombo::toString()
// display string — that string form is explicitly documented as
// non-round-tripping (see IGlobalHotkeyManager.h), so the wire format
// matches settings::HotkeyBinding's own on-disk representation exactly.
// SettingsManager::setHotkey() publishes EventType::SettingsChanged
// itself, which GlobalHotkeyFeature is subscribed to and reconciles its
// live registration from — this handler never touches the platform
// hotkey manager directly (§2.2 platform isolation).
void registerSetHotkeyHandler(Dispatcher& dispatcher, settings::SettingsManager& settingsManager,
                              const HandlerHooks& hooks) {
    dispatcher.registerHandler(
        kSetHotkey, [&settingsManager, &hooks](const Message& request, Dispatcher::ReplyCallback reply) {
            Message message;

            if (!request.payload.contains("id") || !request.payload["id"].is_string() ||
                !request.payload.contains("modifiers") || !request.payload["modifiers"].is_number_integer() ||
                !request.payload.contains("key") || !request.payload["key"].is_number_integer()) {
                message.type = kError;
                message.payload = {
                    {"reason", "SetHotkey requires a string 'id' and integer 'modifiers'/'key' fields"}};
                reply(std::move(message));
                return;
            }

            const QString id = QString::fromStdString(request.payload["id"].get<std::string>());
            platform::HotkeyCombo combo;
            combo.modifiers = static_cast<Qt::KeyboardModifiers>(request.payload["modifiers"].get<int>());
            combo.key = static_cast<Qt::Key>(request.payload["key"].get<int>());

            logInfo(QStringLiteral("SetHotkey request received: id='%1', combo='%2'").arg(id, combo.toString()));

            // The same rules the settings window records by, so a shortcut like
            // Ctrl+C can't be stored even if some other client asks for it.
            if (const ui::HotkeyIssue issue = ui::checkHotkey(combo); issue != ui::HotkeyIssue::None) {
                const std::string code = ui::hotkeyIssueCode(issue).toStdString();
                message.type = kError;
                message.payload = {{"reason", "shortcut not allowed: " + code}, {"code", code}};
                reply(std::move(message));
                return;
            }

            if (hooks.applyHotkey) {
                // Try the OS registration first; a combo that can't be
                // registered must not end up stored (the settings window
                // shows the failure and keeps the previous shortcut).
                const QString failure = hooks.applyHotkey(id, combo);
                if (!failure.isEmpty()) {
                    message.type = kError;
                    message.payload = {{"reason", failure.toStdString()}, {"code", failure.toStdString()}};
                    reply(std::move(message));
                    return;
                }
            } else {
                settingsManager.setHotkey(id, combo);
            }

            message.type = kAck;
            message.payload = {{"acknowledged", kSetHotkey}};
            reply(std::move(message));
        });
}

} // namespace lancue::ipc::handlers
