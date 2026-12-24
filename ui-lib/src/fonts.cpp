#include "lancueui/fonts.h"

#include <QFontDatabase>
#include <QStringList>

#include "corelib/logging/logger.h"

namespace lancue::ui {

void loadApplicationFonts() {
    // One addApplicationFont() call per embedded file — the four weights
    // per family bundled in fonts.qrc (Regular/Medium/SemiBold/Bold).
    // The toast only uses SemiBold and Regular; the settings window also
    // uses Medium. Loading all four is a one-time startup cost either way.
    const QStringList files{
        QStringLiteral(":/fonts/manrope/Manrope-Regular.ttf"),
        QStringLiteral(":/fonts/manrope/Manrope-Medium.ttf"),
        QStringLiteral(":/fonts/manrope/Manrope-SemiBold.ttf"),
        QStringLiteral(":/fonts/manrope/Manrope-Bold.ttf"),
        QStringLiteral(":/fonts/vazirmatn/Vazirmatn-Regular.ttf"),
        QStringLiteral(":/fonts/vazirmatn/Vazirmatn-Medium.ttf"),
        QStringLiteral(":/fonts/vazirmatn/Vazirmatn-SemiBold.ttf"),
        QStringLiteral(":/fonts/vazirmatn/Vazirmatn-Bold.ttf"),
    };

    for (const auto& path : files) {
        const int id = QFontDatabase::addApplicationFont(path);
        if (id == -1) {
            // Not fatal: Qt substitutes the nearest installed font for
            // any family this fails to register, so the toast still
            // renders text, just not in the intended typeface — worth a
            // loud log (a resource that should always be present failed
            // to load, likely a packaging/qrc mistake) but not worth
            // aborting startup over.
            logError(QStringLiteral("ui::loadApplicationFonts: failed to load bundled font '%1'.").arg(path));
        }
    }

    // One line that answers "did the bundled fonts really register, and does
    // Qt think Vazirmatn can draw Arabic script?" — the first thing to check
    // when Persian text looks wrong on someone's machine.
    QStringList registered;
    for (const QString& family : {QStringLiteral("Manrope"), QStringLiteral("Manrope Medium"), QStringLiteral("Manrope SemiBold"),
                                  QStringLiteral("Vazirmatn"), QStringLiteral("Vazirmatn Medium"),
                                  QStringLiteral("Vazirmatn SemiBold")}) {
        registered << QStringLiteral("%1=%2").arg(family, QFontDatabase::hasFamily(family) ? QStringLiteral("yes") : QStringLiteral("NO"));
    }
    logInfo(QStringLiteral("ui::loadApplicationFonts: families %1; Vazirmatn supports Arabic script: %2")
                .arg(registered.join(QStringLiteral(", ")),
                     QFontDatabase::writingSystems(QStringLiteral("Vazirmatn")).contains(QFontDatabase::Arabic)
                         ? QStringLiteral("yes")
                         : QStringLiteral("NO")));
}

QString titleFontFamily(i18n::AppLanguage language) {
    switch (language) {
        case i18n::AppLanguage::Persian:
            return QStringLiteral("Vazirmatn SemiBold");
        case i18n::AppLanguage::English:
        default:
            return QStringLiteral("Manrope SemiBold");
    }
}

QString bodyFontFamily(i18n::AppLanguage language) {
    switch (language) {
        case i18n::AppLanguage::Persian:
            return QStringLiteral("Vazirmatn");
        case i18n::AppLanguage::English:
        default:
            return QStringLiteral("Manrope");
    }
}

QString mediumFontFamily(i18n::AppLanguage language) {
    switch (language) {
        case i18n::AppLanguage::Persian:
            return QStringLiteral("Vazirmatn Medium");
        case i18n::AppLanguage::English:
        default:
            return QStringLiteral("Manrope Medium");
    }
}

namespace {

QString familyFor(i18n::AppLanguage language, FontWeight weight) {
    switch (weight) {
        case FontWeight::SemiBold:
            return titleFontFamily(language);
        case FontWeight::Medium:
            return mediumFontFamily(language);
        case FontWeight::Regular:
        default:
            return bodyFontFamily(language);
    }
}

} // namespace

QFont makeFont(const tokens::TextStyle& style, FontWeight weight, i18n::AppLanguage language) {
    const i18n::AppLanguage other =
        language == i18n::AppLanguage::Persian ? i18n::AppLanguage::English : i18n::AppLanguage::Persian;

    QFont font;
    font.setFamilies({familyFor(language, weight), familyFor(other, weight)});
    font.setPixelSize(style.pixelSize);
    return font;
}

} // namespace lancue::ui
