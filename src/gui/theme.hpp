#pragma once

#include <QString>

namespace musicdl {

class ThemeManager {
public:
    static QString DarkStylesheet();
    static QString LightStylesheet();
    static QString StylesheetFor(const QString& theme_name);
};

} /* namespace musicdl */
