#include "core/Settings.h"

#include <QCommandLineParser>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace dov {

namespace {

struct CornerName {
    Qt::Corner corner;
    QLatin1StringView name;
};

constexpr CornerName cornerNames[] = {
    {Qt::TopLeftCorner, "top-left"_L1},
    {Qt::TopRightCorner, "top-right"_L1},
    {Qt::BottomLeftCorner, "bottom-left"_L1},
    {Qt::BottomRightCorner, "bottom-right"_L1},
};

/// Keeps hand-edited or command line values inside what the UI can handle.
void sanitize(Settings &s)
{
    s.tileWidth = std::clamp(s.tileWidth, 64, 1920);
    s.columns = std::clamp(s.columns, 1, 12);
    s.spacing = std::clamp(s.spacing, 0, 128);
    s.opacity = std::clamp(s.opacity, 0.05, 1.0);
    s.capture.maxWidth = std::clamp(s.capture.maxWidth, 64, 3840);
    s.capture.maxHeight = std::clamp(s.capture.maxHeight, 64, 2160);
    s.capture.framesPerSecond = std::clamp(s.capture.framesPerSecond, 1, 60);
    s.capture.quality = std::clamp(s.capture.quality, 0.05, 1.0);
}

} // namespace

QString Settings::filePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + "/discord-overlay/discord-overlay.conf"_L1;
}

QString Settings::cornerName(Qt::Corner corner)
{
    for (const CornerName &entry : cornerNames) {
        if (entry.corner == corner)
            return entry.name;
    }
    return cornerNames[1].name;
}

Qt::Corner Settings::cornerFromName(const QString &name, Qt::Corner fallback)
{
    for (const CornerName &entry : cornerNames) {
        if (entry.name == name)
            return entry.corner;
    }
    return fallback;
}

Settings Settings::load()
{
    Settings s;
    const QSettings file(filePath(), QSettings::IniFormat);

    s.placement.corner = cornerFromName(file.value("overlay/corner").toString(), s.placement.corner);
    s.placement.margin.setX(file.value("overlay/marginX", s.placement.margin.x()).toInt());
    s.placement.margin.setY(file.value("overlay/marginY", s.placement.margin.y()).toInt());
    s.placement.screenName = file.value("overlay/screen").toString();

    s.tileWidth = file.value("tiles/width", s.tileWidth).toInt();
    s.columns = file.value("tiles/columns", s.columns).toInt();
    s.spacing = file.value("tiles/spacing", s.spacing).toInt();
    s.opacity = file.value("tiles/opacity", s.opacity).toDouble();
    s.showNames = file.value("tiles/showNames", s.showNames).toBool();
    s.showParticipantsWithoutVideo
        = file.value("tiles/showParticipantsWithoutVideo", s.showParticipantsWithoutVideo).toBool();

    s.capture.maxWidth = file.value("capture/maxWidth", s.capture.maxWidth).toInt();
    s.capture.maxHeight = file.value("capture/maxHeight", s.capture.maxHeight).toInt();
    s.capture.framesPerSecond = file.value("capture/framesPerSecond", s.capture.framesPerSecond).toInt();
    s.capture.quality = file.value("capture/quality", s.capture.quality).toDouble();
    s.capture.includeSelf = file.value("capture/includeSelf", s.capture.includeSelf).toBool();
    s.capture.includeScreens = file.value("capture/includeScreens", s.capture.includeScreens).toBool();

    sanitize(s);
    return s;
}

void Settings::save() const
{
    QSettings file(filePath(), QSettings::IniFormat);

    file.setValue("overlay/corner", cornerName(placement.corner));
    file.setValue("overlay/marginX", placement.margin.x());
    file.setValue("overlay/marginY", placement.margin.y());
    file.setValue("overlay/screen", placement.screenName);

    file.setValue("tiles/width", tileWidth);
    file.setValue("tiles/columns", columns);
    file.setValue("tiles/spacing", spacing);
    file.setValue("tiles/opacity", opacity);
    file.setValue("tiles/showNames", showNames);
    file.setValue("tiles/showParticipantsWithoutVideo", showParticipantsWithoutVideo);

    file.setValue("capture/maxWidth", capture.maxWidth);
    file.setValue("capture/maxHeight", capture.maxHeight);
    file.setValue("capture/framesPerSecond", capture.framesPerSecond);
    file.setValue("capture/quality", capture.quality);
    file.setValue("capture/includeSelf", capture.includeSelf);
    file.setValue("capture/includeScreens", capture.includeScreens);
}

void Settings::addCommandLineOptions(QCommandLineParser &parser)
{
    parser.addOptions({
        {u"corner"_s, u"Screen corner: top-left, top-right, bottom-left, bottom-right."_s, u"corner"_s},
        {u"margin"_s, u"Distance from the corner in pixels, as X,Y."_s, u"x,y"_s},
        {u"screen"_s, u"Name of the screen to show the overlay on (see --list-screens)."_s, u"name"_s},
        {u"tile-width"_s, u"Width of one tile in pixels."_s, u"pixels"_s},
        {u"columns"_s, u"Tiles per row; 1 gives a vertical strip."_s, u"count"_s},
        {u"opacity"_s, u"Tile opacity from 0.05 to 1."_s, u"value"_s},
        {u"fps"_s, u"Frames per second captured per video."_s, u"count"_s},
        {u"video-only"_s, u"Hide participants who have no camera or screen share."_s},
    });
}

void Settings::applyCommandLine(const QCommandLineParser &parser)
{
    if (parser.isSet(u"corner"_s))
        placement.corner = cornerFromName(parser.value(u"corner"_s), placement.corner);
    if (parser.isSet(u"margin"_s)) {
        const QStringList parts = parser.value(u"margin"_s).split(u',');
        if (parts.size() == 2)
            placement.margin = QPoint(parts.at(0).toInt(), parts.at(1).toInt());
    }
    if (parser.isSet(u"screen"_s))
        placement.screenName = parser.value(u"screen"_s);
    if (parser.isSet(u"tile-width"_s))
        tileWidth = parser.value(u"tile-width"_s).toInt();
    if (parser.isSet(u"columns"_s))
        columns = parser.value(u"columns"_s).toInt();
    if (parser.isSet(u"opacity"_s))
        opacity = parser.value(u"opacity"_s).toDouble();
    if (parser.isSet(u"fps"_s))
        capture.framesPerSecond = parser.value(u"fps"_s).toInt();
    if (parser.isSet(u"video-only"_s))
        showParticipantsWithoutVideo = false;

    sanitize(*this);
}

} // namespace dov
