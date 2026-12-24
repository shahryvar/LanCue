#pragma once

#include <QString>
#include <QStringList>

namespace lancue::ui {

// Lowercases and folds text so Persian and English queries match the way a
// user expects: Arabic yeh/kaf become the Persian letters, diacritics,
// tatweel and ZWNJ disappear, and every digit script becomes ASCII.
QString normalizeSearchText(const QString& text);

// Splits a normalized query on whitespace.
QStringList searchTokens(const QString& normalizedQuery);

// 0 unless every token starts some word of `normalizedHaystack` (typing the
// middle of a word doesn't match); higher means a better match.
int searchScore(const QString& normalizedHaystack, const QStringList& tokens);

} // namespace lancue::ui
