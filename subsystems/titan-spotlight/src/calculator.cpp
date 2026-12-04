#include "calculator.h"

#include <QJSEngine>
#include <QJSValue>
#include <QRegularExpression>
#include <QHash>
#include <cmath>
#include <limits>

namespace {

QString formatNumber(double num)
{
    if (std::abs(num) < 1e-12) num = 0.0;
    if (std::floor(num) == num && std::abs(num) < 1e14) {
        return QString::number(static_cast<qint64>(num));
    }
    return QString::number(num, 'g', 10);
}

QString formatNumberWithCommas(double num)
{
    const QString raw = formatNumber(num);
    if (raw.contains(QLatin1Char('e')) || raw.contains(QLatin1Char('E'))) {
        return raw;
    }
    const bool neg = raw.startsWith(QLatin1Char('-'));
    QString body = neg ? raw.mid(1) : raw;
    const int dot = body.indexOf(QLatin1Char('.'));
    QString intPart = dot >= 0 ? body.left(dot) : body;
    QString fracPart = dot >= 0 ? body.mid(dot) : QString();

    QString grouped;
    int count = 0;
    for (int i = intPart.size() - 1; i >= 0; --i) {
        if (count > 0 && count % 3 == 0) {
            grouped.prepend(QLatin1Char(','));
        }
        grouped.prepend(intPart.at(i));
        ++count;
    }
    return (neg ? QStringLiteral("-") : QString()) + grouped + fracPart;
}

QStringList integerBreakdown(qint64 n)
{
    QStringList lines;
    const quint64 u = static_cast<quint64>(n);
    lines << QStringLiteral("DEC  %1").arg(QString::number(n));
    if (n >= 0 && n <= 0xFFFFFFFFFFFFLL) {
        lines << QStringLiteral("HEX  0x%1").arg(QString::number(u, 16).toUpper());
        lines << QStringLiteral("OCT  0o%1").arg(QString::number(u, 8));
        if (n <= 0xFFFFFFFFLL) {
            lines << QStringLiteral("BIN  0b%1").arg(QString::number(u, 2));
        }
    }
    return lines;
}

struct UnitDef {
    QString group;
    QString display;
    double toBase; // factor to canonical base unit (m, g, B, s)
};

const QHash<QString, UnitDef> &unitTable()
{
    static const QHash<QString, UnitDef> table = {
        // Length (base: meter)
        {QStringLiteral("mm"),          {QStringLiteral("Length"), QStringLiteral("mm"),  0.001}},
        {QStringLiteral("millimeter"),  {QStringLiteral("Length"), QStringLiteral("mm"),  0.001}},
        {QStringLiteral("millimeters"), {QStringLiteral("Length"), QStringLiteral("mm"),  0.001}},
        {QStringLiteral("cm"),          {QStringLiteral("Length"), QStringLiteral("cm"),  0.01}},
        {QStringLiteral("centimeter"),  {QStringLiteral("Length"), QStringLiteral("cm"),  0.01}},
        {QStringLiteral("centimeters"), {QStringLiteral("Length"), QStringLiteral("cm"),  0.01}},
        {QStringLiteral("m"),           {QStringLiteral("Length"), QStringLiteral("m"),   1.0}},
        {QStringLiteral("meter"),       {QStringLiteral("Length"), QStringLiteral("m"),   1.0}},
        {QStringLiteral("meters"),      {QStringLiteral("Length"), QStringLiteral("m"),   1.0}},
        {QStringLiteral("km"),          {QStringLiteral("Length"), QStringLiteral("km"),  1000.0}},
        {QStringLiteral("kilometer"),   {QStringLiteral("Length"), QStringLiteral("km"),  1000.0}},
        {QStringLiteral("kilometers"),  {QStringLiteral("Length"), QStringLiteral("km"),  1000.0}},
        {QStringLiteral("in"),          {QStringLiteral("Length"), QStringLiteral("in"),  0.0254}},
        {QStringLiteral("inch"),        {QStringLiteral("Length"), QStringLiteral("in"),  0.0254}},
        {QStringLiteral("inches"),      {QStringLiteral("Length"), QStringLiteral("in"),  0.0254}},
        {QStringLiteral("ft"),          {QStringLiteral("Length"), QStringLiteral("ft"),  0.3048}},
        {QStringLiteral("foot"),        {QStringLiteral("Length"), QStringLiteral("ft"),  0.3048}},
        {QStringLiteral("feet"),        {QStringLiteral("Length"), QStringLiteral("ft"),  0.3048}},
        {QStringLiteral("yd"),          {QStringLiteral("Length"), QStringLiteral("yd"),  0.9144}},
        {QStringLiteral("yard"),        {QStringLiteral("Length"), QStringLiteral("yd"),  0.9144}},
        {QStringLiteral("yards"),       {QStringLiteral("Length"), QStringLiteral("yd"),  0.9144}},
        {QStringLiteral("mi"),          {QStringLiteral("Length"), QStringLiteral("mi"),  1609.344}},
        {QStringLiteral("mile"),        {QStringLiteral("Length"), QStringLiteral("mi"),  1609.344}},
        {QStringLiteral("miles"),       {QStringLiteral("Length"), QStringLiteral("mi"),  1609.344}},

        // Mass (base: gram)
        {QStringLiteral("mg"),        {QStringLiteral("Mass"), QStringLiteral("mg"), 0.001}},
        {QStringLiteral("g"),         {QStringLiteral("Mass"), QStringLiteral("g"),  1.0}},
        {QStringLiteral("gram"),      {QStringLiteral("Mass"), QStringLiteral("g"),  1.0}},
        {QStringLiteral("grams"),     {QStringLiteral("Mass"), QStringLiteral("g"),  1.0}},
        {QStringLiteral("kg"),        {QStringLiteral("Mass"), QStringLiteral("kg"), 1000.0}},
        {QStringLiteral("kilogram"),  {QStringLiteral("Mass"), QStringLiteral("kg"), 1000.0}},
        {QStringLiteral("kilograms"), {QStringLiteral("Mass"), QStringLiteral("kg"), 1000.0}},
        {QStringLiteral("oz"),        {QStringLiteral("Mass"), QStringLiteral("oz"), 28.349523125}},
        {QStringLiteral("lb"),        {QStringLiteral("Mass"), QStringLiteral("lb"), 453.59237}},
        {QStringLiteral("lbs"),       {QStringLiteral("Mass"), QStringLiteral("lb"), 453.59237}},
        {QStringLiteral("pound"),     {QStringLiteral("Mass"), QStringLiteral("lb"), 453.59237}},
        {QStringLiteral("pounds"),    {QStringLiteral("Mass"), QStringLiteral("lb"), 453.59237}},
        {QStringLiteral("t"),         {QStringLiteral("Mass"), QStringLiteral("t"),  1000000.0}},
        {QStringLiteral("tonne"),     {QStringLiteral("Mass"), QStringLiteral("t"),  1000000.0}},

        // Data / Storage (base: byte)
        {QStringLiteral("b"),    {QStringLiteral("Data"), QStringLiteral("B"),   1.0}},
        {QStringLiteral("byte"), {QStringLiteral("Data"), QStringLiteral("B"),   1.0}},
        {QStringLiteral("bytes"),{QStringLiteral("Data"), QStringLiteral("B"),   1.0}},
        {QStringLiteral("kb"),   {QStringLiteral("Data"), QStringLiteral("KB"),  1000.0}},
        {QStringLiteral("mb"),   {QStringLiteral("Data"), QStringLiteral("MB"),  1e6}},
        {QStringLiteral("gb"),   {QStringLiteral("Data"), QStringLiteral("GB"),  1e9}},
        {QStringLiteral("tb"),   {QStringLiteral("Data"), QStringLiteral("TB"),  1e12}},
        {QStringLiteral("kib"),  {QStringLiteral("Data"), QStringLiteral("KiB"), 1024.0}},
        {QStringLiteral("mib"),  {QStringLiteral("Data"), QStringLiteral("MiB"), 1024.0 * 1024.0}},
        {QStringLiteral("gib"),  {QStringLiteral("Data"), QStringLiteral("GiB"), 1024.0 * 1024.0 * 1024.0}},
        {QStringLiteral("tib"),  {QStringLiteral("Data"), QStringLiteral("TiB"), 1024.0 * 1024.0 * 1024.0 * 1024.0}},

        // Time (base: second)
        {QStringLiteral("ms"),      {QStringLiteral("Time"), QStringLiteral("ms"),  0.001}},
        {QStringLiteral("s"),       {QStringLiteral("Time"), QStringLiteral("s"),   1.0}},
        {QStringLiteral("sec"),     {QStringLiteral("Time"), QStringLiteral("s"),   1.0}},
        {QStringLiteral("secs"),    {QStringLiteral("Time"), QStringLiteral("s"),   1.0}},
        {QStringLiteral("second"),  {QStringLiteral("Time"), QStringLiteral("s"),   1.0}},
        {QStringLiteral("seconds"), {QStringLiteral("Time"), QStringLiteral("s"),   1.0}},
        {QStringLiteral("min"),     {QStringLiteral("Time"), QStringLiteral("min"), 60.0}},
        {QStringLiteral("mins"),    {QStringLiteral("Time"), QStringLiteral("min"), 60.0}},
        {QStringLiteral("minute"),  {QStringLiteral("Time"), QStringLiteral("min"), 60.0}},
        {QStringLiteral("minutes"), {QStringLiteral("Time"), QStringLiteral("min"), 60.0}},
        {QStringLiteral("h"),       {QStringLiteral("Time"), QStringLiteral("h"),   3600.0}},
        {QStringLiteral("hr"),      {QStringLiteral("Time"), QStringLiteral("h"),   3600.0}},
        {QStringLiteral("hrs"),     {QStringLiteral("Time"), QStringLiteral("h"),   3600.0}},
        {QStringLiteral("hour"),    {QStringLiteral("Time"), QStringLiteral("h"),   3600.0}},
        {QStringLiteral("hours"),   {QStringLiteral("Time"), QStringLiteral("h"),   3600.0}},
        {QStringLiteral("d"),       {QStringLiteral("Time"), QStringLiteral("d"),   86400.0}},
        {QStringLiteral("day"),     {QStringLiteral("Time"), QStringLiteral("d"),   86400.0}},
        {QStringLiteral("days"),    {QStringLiteral("Time"), QStringLiteral("d"),   86400.0}},
        {QStringLiteral("wk"),      {QStringLiteral("Time"), QStringLiteral("wk"),  604800.0}},
        {QStringLiteral("week"),    {QStringLiteral("Time"), QStringLiteral("wk"),  604800.0}},
        {QStringLiteral("weeks"),   {QStringLiteral("Time"), QStringLiteral("wk"),  604800.0}},
    };
    return table;
}

QString normalizeTempUnit(const QString &u)
{
    const QString l = u.toLower().remove(QStringLiteral("°"));
    if (l == QStringLiteral("c") || l == QStringLiteral("celsius")) return QStringLiteral("C");
    if (l == QStringLiteral("f") || l == QStringLiteral("fahrenheit")) return QStringLiteral("F");
    if (l == QStringLiteral("k") || l == QStringLiteral("kelvin")) return QStringLiteral("K");
    return QString();
}

CalcResult tryBaseConversion(const QString &trimmed)
{
    CalcResult res;

    // 1. Direct hex/binary/octal literal: 0xFF, 0b101010, 0o755
    static const QRegularExpression literalRx(
        QStringLiteral(R"(^(0x[0-9a-fA-F]+|0b[01]+|0o[0-7]+)$)"),
        QRegularExpression::CaseInsensitiveOption);
    if (auto m = literalRx.match(trimmed); m.hasMatch()) {
        const QString lit = m.captured(1).toLower();
        bool ok = false;
        quint64 val = 0;
        if (lit.startsWith(QStringLiteral("0x"))) {
            val = lit.mid(2).toULongLong(&ok, 16);
        } else if (lit.startsWith(QStringLiteral("0b"))) {
            val = lit.mid(2).toULongLong(&ok, 2);
        } else if (lit.startsWith(QStringLiteral("0o"))) {
            val = lit.mid(2).toULongLong(&ok, 8);
        }
        if (ok && val <= static_cast<quint64>(std::numeric_limits<qint64>::max())) {
            const qint64 signedVal = static_cast<qint64>(val);
            res.valid = true;
            res.value = static_cast<double>(signedVal);
            res.formula = trimmed;
            res.formattedResult = formatNumberWithCommas(res.value);
            res.copyValue = QString::number(signedVal);
            res.kind = QStringLiteral("Base Conversion");
            res.subtitle = QStringLiteral("Decimal value");
            res.breakdown = integerBreakdown(signedVal);
            return res;
        }
    }

    // 2. Explicit "<num> to/in hex|bin|oct|dec"
    static const QRegularExpression baseConvRx(
        QStringLiteral(R"(^(0x[0-9a-fA-F]+|0b[01]+|0o[0-7]+|-?\d+)\s+(?:to|in|as)\s+(hex|hexadecimal|bin|binary|oct|octal|dec|decimal)$)"),
        QRegularExpression::CaseInsensitiveOption);
    if (auto m = baseConvRx.match(trimmed); m.hasMatch()) {
        const QString src = m.captured(1).toLower();
        const QString target = m.captured(2).toLower();
        bool ok = false;
        qint64 val = 0;
        if (src.startsWith(QStringLiteral("0x"))) {
            val = static_cast<qint64>(src.mid(2).toULongLong(&ok, 16));
        } else if (src.startsWith(QStringLiteral("0b"))) {
            val = static_cast<qint64>(src.mid(2).toULongLong(&ok, 2));
        } else if (src.startsWith(QStringLiteral("0o"))) {
            val = static_cast<qint64>(src.mid(2).toULongLong(&ok, 8));
        } else {
            val = src.toLongLong(&ok, 10);
        }
        if (!ok || val < 0) return res;

        const quint64 u = static_cast<quint64>(val);
        res.valid = true;
        res.value = static_cast<double>(val);
        res.formula = trimmed;
        res.kind = QStringLiteral("Base Conversion");
        res.breakdown = integerBreakdown(val);

        if (target.startsWith(QStringLiteral("hex"))) {
            res.formattedResult = QStringLiteral("0x%1").arg(QString::number(u, 16).toUpper());
            res.copyValue = res.formattedResult;
            res.subtitle = QStringLiteral("Hexadecimal");
        } else if (target.startsWith(QStringLiteral("bin"))) {
            res.formattedResult = QStringLiteral("0b%1").arg(QString::number(u, 2));
            res.copyValue = res.formattedResult;
            res.subtitle = QStringLiteral("Binary");
        } else if (target.startsWith(QStringLiteral("oct"))) {
            res.formattedResult = QStringLiteral("0o%1").arg(QString::number(u, 8));
            res.copyValue = res.formattedResult;
            res.subtitle = QStringLiteral("Octal");
        } else {
            res.formattedResult = formatNumberWithCommas(res.value);
            res.copyValue = QString::number(val);
            res.subtitle = QStringLiteral("Decimal");
        }
        return res;
    }

    return res;
}

CalcResult tryUnitConversion(const QString &trimmed)
{
    CalcResult res;
    static const QRegularExpression unitRx(
        QStringLiteral(R"(^(-?\d+(?:\.\d+)?)\s*([°a-zA-Z]+)\s+(?:to|in)\s+([°a-zA-Z]+)$)"),
        QRegularExpression::CaseInsensitiveOption);

    const auto m = unitRx.match(trimmed);
    if (!m.hasMatch()) return res;

    bool ok = false;
    const double inputVal = m.captured(1).toDouble(&ok);
    if (!ok) return res;

    const QString fromRaw = m.captured(2);
    const QString toRaw = m.captured(3);

    // Temperature conversion
    const QString fromTemp = normalizeTempUnit(fromRaw);
    const QString toTemp = normalizeTempUnit(toRaw);
    if (!fromTemp.isEmpty() && !toTemp.isEmpty()) {
        double c = inputVal;
        if (fromTemp == QStringLiteral("F")) c = (inputVal - 32.0) * 5.0 / 9.0;
        else if (fromTemp == QStringLiteral("K")) c = inputVal - 273.15;

        double out = c;
        QString outSym = QStringLiteral("°C");
        if (toTemp == QStringLiteral("F")) {
            out = c * 9.0 / 5.0 + 32.0;
            outSym = QStringLiteral("°F");
        } else if (toTemp == QStringLiteral("K")) {
            out = c + 273.15;
            outSym = QStringLiteral("K");
        }

        const double fVal = c * 9.0 / 5.0 + 32.0;
        const double kVal = c + 273.15;

        res.valid = true;
        res.value = out;
        res.formula = QStringLiteral("%1 °%2 → %3").arg(formatNumber(inputVal), fromTemp, outSym);
        res.formattedResult = QStringLiteral("%1 %2").arg(formatNumber(out), outSym);
        res.copyValue = formatNumber(out);
        res.kind = QStringLiteral("Unit Conversion");
        res.subtitle = QStringLiteral("Temperature");
        res.breakdown = {
            QStringLiteral("Celsius     %1 °C").arg(formatNumber(c)),
            QStringLiteral("Fahrenheit  %1 °F").arg(formatNumber(fVal)),
            QStringLiteral("Kelvin      %1 K").arg(formatNumber(kVal))
        };
        return res;
    }

    // Linear unit conversions
    const auto &tbl = unitTable();
    const QString fromKey = fromRaw.toLower();
    const QString toKey = toRaw.toLower();
    if (!tbl.contains(fromKey) || !tbl.contains(toKey)) return res;

    const UnitDef &fromDef = tbl[fromKey];
    const UnitDef &toDef = tbl[toKey];
    if (fromDef.group != toDef.group) return res;

    const double baseVal = inputVal * fromDef.toBase;
    const double outVal = baseVal / toDef.toBase;

    res.valid = true;
    res.value = outVal;
    res.formula = QStringLiteral("%1 %2 → %3").arg(formatNumber(inputVal), fromDef.display, toDef.display);
    res.formattedResult = QStringLiteral("%1 %2").arg(formatNumberWithCommas(outVal), toDef.display);
    res.copyValue = formatNumber(outVal);
    res.kind = QStringLiteral("Unit Conversion");
    res.subtitle = fromDef.group;

    if (fromDef.group == QStringLiteral("Data")) {
        res.breakdown = {
            QStringLiteral("MB   %1").arg(formatNumber(baseVal / 1e6)),
            QStringLiteral("MiB  %1").arg(formatNumber(baseVal / (1024.0 * 1024.0))),
            QStringLiteral("GB   %1").arg(formatNumber(baseVal / 1e9)),
            QStringLiteral("GiB  %1").arg(formatNumber(baseVal / (1024.0 * 1024.0 * 1024.0)))
        };
    } else if (fromDef.group == QStringLiteral("Length")) {
        res.breakdown = {
            QStringLiteral("cm  %1").arg(formatNumber(baseVal / 0.01)),
            QStringLiteral("m   %1").arg(formatNumber(baseVal)),
            QStringLiteral("km  %1").arg(formatNumber(baseVal / 1000.0)),
            QStringLiteral("ft  %1").arg(formatNumber(baseVal / 0.3048)),
            QStringLiteral("mi  %1").arg(formatNumber(baseVal / 1609.344))
        };
    } else if (fromDef.group == QStringLiteral("Mass")) {
        res.breakdown = {
            QStringLiteral("g   %1").arg(formatNumber(baseVal)),
            QStringLiteral("kg  %1").arg(formatNumber(baseVal / 1000.0)),
            QStringLiteral("oz  %1").arg(formatNumber(baseVal / 28.349523125)),
            QStringLiteral("lb  %1").arg(formatNumber(baseVal / 453.59237))
        };
    } else if (fromDef.group == QStringLiteral("Time")) {
        res.breakdown = {
            QStringLiteral("s    %1").arg(formatNumber(baseVal)),
            QStringLiteral("min  %1").arg(formatNumber(baseVal / 60.0)),
            QStringLiteral("h    %1").arg(formatNumber(baseVal / 3600.0)),
            QStringLiteral("d    %1").arg(formatNumber(baseVal / 86400.0))
        };
    }

    return res;
}

} // namespace

bool SpotlightCalculator::isLikelyMath(const QString &input)
{
    QString trimmed = input.trimmed();
    if (trimmed.startsWith(QLatin1Char('='))) {
        trimmed = trimmed.mid(1).trimmed();
    }
    if (trimmed.isEmpty()) return false;

    static const QRegularExpression digitRx(QStringLiteral("[0-9]"));
    if (!trimmed.contains(digitRx)) return false;

    // Must not contain shell redirect / pipe / path separator prefix
    if (trimmed.startsWith(QLatin1Char('/')) || trimmed.startsWith(QStringLiteral("~/"))) {
        return false;
    }
    if (trimmed.contains(QLatin1Char('>')) || trimmed.contains(QLatin1Char('|')) ||
        trimmed.contains(QLatin1Char('&')) || trimmed.contains(QLatin1Char(';'))) {
        return false;
    }

    static const QRegularExpression opRx(
        QStringLiteral(R"([\+\-\*\/\^\%]|sqrt|sin|cos|tan|log|log10|abs|floor|ceil|round|pi|pow)"),
        QRegularExpression::CaseInsensitiveOption);
    if (!trimmed.contains(opRx)) return false;

    // Guard against flags like "--help" or filenames like "report-2026"
    if (trimmed.startsWith(QLatin1Char('-')) && !trimmed.contains(QRegularExpression(R"([\+\*\/])"))) {
        if (trimmed.contains(QRegularExpression(R"([a-zA-Z]{2,})"))) return false;
    }
    if (trimmed.contains(QRegularExpression(R"([a-zA-Z_]{2,}\s*-\s*\d)"))) {
        return false;
    }

    return true;
}

CalcResult SpotlightCalculator::evaluate(const QString &expression)
{
    QString trimmed = expression.trimmed();
    if (trimmed.startsWith(QLatin1Char('='))) {
        trimmed = trimmed.mid(1).trimmed();
    }
    if (trimmed.isEmpty()) return {};

    // 1. Base conversion (0xFF, 255 to hex, 0b1010 to dec, etc.)
    if (CalcResult baseRes = tryBaseConversion(trimmed); baseRes.valid) {
        return baseRes;
    }

    // 2. Unit conversion (10 km to mi, 72 f to c, 4096 mib to gib, etc.)
    if (CalcResult unitRes = tryUnitConversion(trimmed); unitRes.valid) {
        return unitRes;
    }

    // 3. Mathematical expression
    CalcResult result;
    if (!isLikelyMath(trimmed)) return result;

    QString sanitized = trimmed;

    // Support "X% of Y" -> ((X / 100.0) * Y)
    static const QRegularExpression pctOfRx(
        QStringLiteral(R"((\d+(?:\.\d+)?)\s*%\s*(?:of|\*)\s*(\d+(?:\.\d+)?))"),
        QRegularExpression::CaseInsensitiveOption);
    sanitized.replace(pctOfRx, QStringLiteral("((\\1 / 100.0) * \\2)"));

    // Replace ^ with ** for exponentiation
    sanitized.replace(QLatin1Char('^'), QStringLiteral("**"));

    // Replace math function names with Math.fn
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bsqrt\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.sqrt"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bsin\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.sin"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bcos\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.cos"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\btan\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.tan"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\babs\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.abs"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\blog10\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.log10"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\blog\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.log"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bfloor\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.floor"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bceil\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.ceil"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bround\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.round"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bpow\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.pow"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\bpi\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.PI"));
    sanitized.replace(QRegularExpression(QStringLiteral(R"(\be\b)"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("Math.E"));

    // Strip known safe tokens and verify no stray identifiers remain
    QString check = sanitized;
    check.remove(QRegularExpression(QStringLiteral(R"(Math\.(sqrt|sin|cos|tan|abs|log10|log|floor|ceil|round|pow|PI|E))")));
    check.remove(QRegularExpression(QStringLiteral(R"(0x[0-9a-fA-F]+|0b[01]+|0o[0-7]+)")));
    if (check.contains(QRegularExpression(QStringLiteral(R"([^0-9\.\+\-\*\/\%\(\)\s,])")))) {
        return result;
    }

    QJSEngine engine;
    const QJSValue val = engine.evaluate(sanitized);

    if (val.isError() || !val.isNumber()) {
        return result;
    }

    const double num = val.toNumber();
    if (std::isnan(num) || std::isinf(num)) {
        return result;
    }

    result.valid = true;
    result.value = num;
    result.formula = trimmed;
    result.formattedResult = formatNumberWithCommas(num);
    result.copyValue = formatNumber(num);
    result.kind = QStringLiteral("Calculation");
    result.subtitle = QStringLiteral("Math expression");

    if (std::floor(num) == num && num >= 0 && num <= 0xFFFFFFFFFFFFLL) {
        result.breakdown = integerBreakdown(static_cast<qint64>(num));
    }

    return result;
}
