#include "corelib/ui/search_text.h"

namespace lancue::ui {

QString normalizeSearchText(const QString& text) {
    QString out;
    out.reserve(text.size());
    for (const QChar ch : text) {
        const char16_t c = ch.unicode();
        // Diacritics (tashkeel, dagger alef), tatweel, ZWNJ/ZWJ, LRM/RLM.
        if ((c >= 0x064B && c <= 0x065F) || c == 0x0670 || c == 0x0640 || c == 0x200C || c == 0x200D ||
            c == 0x200E || c == 0x200F) {
            continue;
        }
        if (c == 0x064A || c == 0x0649) { // Arabic yeh, alef maksura -> Persian yeh
            out += QChar(0x06CC);
        } else if (c == 0x0643) { // Arabic kaf -> Persian keheh
            out += QChar(0x06A9);
        } else if (c >= 0x06F0 && c <= 0x06F9) {
            out += QChar(u'0' + (c - 0x06F0));
        } else if (c >= 0x0660 && c <= 0x0669) {
            out += QChar(u'0' + (c - 0x0660));
        } else {
            out += ch.toLower();
        }
    }
    return out.simplified();
}

QStringList searchTokens(const QString& normalizedQuery) {
    return normalizedQuery.split(QChar(u' '), Qt::SkipEmptyParts);
}

int searchScore(const QString& haystack, const QStringList& tokens) {
    if (tokens.isEmpty()) {
        return 0;
    }
    int score = 0;
    for (const QString& token : tokens) {
        // The token has to start a word of the haystack.
        qsizetype at = haystack.indexOf(token);
        while (at > 0 && haystack.at(at - 1) != QChar(u' ')) {
            at = haystack.indexOf(token, at + 1);
        }
        if (at < 0) {
            return 0;
        }
        score += at == 0 ? 3 : 2; // the very first word counts a little more
    }
    return score;
}

} // namespace lancue::ui
