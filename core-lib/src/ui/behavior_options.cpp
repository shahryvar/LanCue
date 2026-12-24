#include "corelib/ui/behavior_options.h"

namespace lancue::ui {

QString toCode(CloseAction action) {
    return action == CloseAction::Quit ? QStringLiteral("quit") : QStringLiteral("tray");
}

CloseAction closeActionFromCode(const QString& code, CloseAction fallback) {
    if (code.compare(QStringLiteral("quit"), Qt::CaseInsensitive) == 0) {
        return CloseAction::Quit;
    }
    if (code.compare(QStringLiteral("tray"), Qt::CaseInsensitive) == 0) {
        return CloseAction::Tray;
    }
    return fallback;
}

QString toCode(UpdateCheckInterval interval) {
    switch (interval) {
        case UpdateCheckInterval::Never:
            return QStringLiteral("never");
        case UpdateCheckInterval::Daily:
            return QStringLiteral("daily");
        case UpdateCheckInterval::Weekly:
            return QStringLiteral("weekly");
        case UpdateCheckInterval::Monthly:
            return QStringLiteral("monthly");
    }
    return QStringLiteral("weekly");
}

UpdateCheckInterval updateIntervalFromCode(const QString& code, UpdateCheckInterval fallback) {
    for (const UpdateCheckInterval interval : {UpdateCheckInterval::Never, UpdateCheckInterval::Daily,
                                               UpdateCheckInterval::Weekly, UpdateCheckInterval::Monthly}) {
        if (code.compare(toCode(interval), Qt::CaseInsensitive) == 0) {
            return interval;
        }
    }
    return fallback;
}

qint64 updateIntervalSeconds(UpdateCheckInterval interval) {
    constexpr qint64 kDay = 24 * 60 * 60;
    switch (interval) {
        case UpdateCheckInterval::Never:
            return 0;
        case UpdateCheckInterval::Daily:
            return kDay;
        case UpdateCheckInterval::Weekly:
            return 7 * kDay;
        case UpdateCheckInterval::Monthly:
            return 30 * kDay;
    }
    return 0;
}

} // namespace lancue::ui
