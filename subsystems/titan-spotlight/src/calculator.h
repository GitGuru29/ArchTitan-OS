#pragma once

#include <QString>
#include <QStringList>

struct CalcResult {
    bool valid = false;
    double value = 0.0;
    QString formula;
    QString formattedResult;
    QString copyValue;
    QString kind;        // "Calculation", "Unit Conversion", "Base Conversion"
    QString subtitle;    // Short category description
    QStringList breakdown; // Extra lines for the preview pane (e.g. "HEX: 0xFF")
};

class SpotlightCalculator {
public:
    static CalcResult evaluate(const QString &expression);
    static bool isLikelyMath(const QString &input);
};
