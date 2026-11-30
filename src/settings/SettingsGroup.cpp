// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/SettingsGroup.h"

#include <QColor>
#include <QMetaProperty>
#include <QSettings>

namespace afterimage {

namespace {

/// The group's own settings: every stored property declared below
/// SettingsGroup in the class hierarchy.
template<typename Visitor>
void forEachSetting(const QObject *group, Visitor visit)
{
    const QMetaObject *meta = group->metaObject();
    for (int i = SettingsGroup::staticMetaObject.propertyCount(); i < meta->propertyCount(); ++i) {
        const QMetaProperty property = meta->property(i);
        if (property.isWritable() && property.isStored())
            visit(property);
    }
}

// Enums and colours get a readable spelling in the config file instead of
// QSettings' opaque defaults (a bare number, a "@Variant(...)" blob).
QVariant toFile(const QMetaProperty &property, const QVariant &value)
{
    if (property.isEnumType())
        return QString::fromLatin1(property.enumerator().valueToKey(value.toInt()));
    if (property.metaType() == QMetaType::fromType<QColor>())
        return value.value<QColor>().name(QColor::HexArgb);
    return value;
}

QVariant fromFile(const QMetaProperty &property, const QVariant &stored, const QVariant &fallback)
{
    if (property.isEnumType()) {
        bool ok = false;
        const int value = property.enumerator().keyToValue(stored.toString().toLatin1().constData(), &ok);
        return ok ? QVariant(value) : fallback;
    }
    if (property.metaType() == QMetaType::fromType<QColor>()) {
        const QColor colour(stored.toString());
        return colour.isValid() ? QVariant(colour) : fallback;
    }
    QVariant converted = stored;
    return converted.convert(property.metaType()) ? converted : fallback;
}

} // namespace

SettingsGroup::SettingsGroup(QString name, QObject *parent)
    : QObject(parent)
    , m_name(std::move(name))
{
}

void SettingsGroup::captureDefaults()
{
    forEachSetting(this, [this](const QMetaProperty &property) {
        m_defaults.insert(QString::fromLatin1(property.name()), property.read(this));
    });
}

void SettingsGroup::load(const QSettings &file)
{
    forEachSetting(this, [this, &file](const QMetaProperty &property) {
        const QString key = m_name + u'/' + QLatin1StringView(property.name());
        if (!file.contains(key))
            return;
        // Goes through the setter, so out-of-range values in a hand-edited
        // file are clamped exactly like values from the user interface.
        property.write(this, fromFile(property, file.value(key), property.read(this)));
    });
}

void SettingsGroup::save(QSettings &file) const
{
    forEachSetting(this, [this, &file](const QMetaProperty &property) {
        file.setValue(m_name + u'/' + QLatin1StringView(property.name()), toFile(property, property.read(this)));
    });
}

void SettingsGroup::resetToDefaults()
{
    forEachSetting(this, [this](const QMetaProperty &property) {
        property.write(this, m_defaults.value(QString::fromLatin1(property.name())));
    });
}

QVariant SettingsGroup::defaultValue(const QString &property) const
{
    return m_defaults.value(property);
}

bool SettingsGroup::isModified() const
{
    bool modified = false;
    forEachSetting(this, [this, &modified](const QMetaProperty &property) {
        if (property.read(this) != m_defaults.value(QString::fromLatin1(property.name())))
            modified = true;
    });
    return modified;
}

} // namespace afterimage
