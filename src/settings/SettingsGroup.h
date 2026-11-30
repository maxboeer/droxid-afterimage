// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <utility>

class QSettings;

namespace afterimage {

/// One page worth of related settings.
///
/// A subclass only declares its settings as Q_PROPERTYs (all sharing the
/// changed() notifier) with getters and validating setters. Everything else
/// works on those properties through Qt's meta-object system, in this base
/// class: reading and writing the config file, remembering the defaults, and
/// resetting. Adding a setting therefore means adding one property.
class SettingsGroup : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
public:
    /// Section name in the config file.
    QString name() const { return m_name; }

    /// Reads the group's section. Values go through the property setters,
    /// which therefore must validate (clamp) what they are given; missing or
    /// unparsable keys leave the current value.
    void load(const QSettings &file);
    /// Writes every setting of the group, including those at their default.
    void save(QSettings &file) const;

    Q_INVOKABLE void resetToDefaults();
    /// The built-in value of one setting, e.g. for a "default: ..." hint.
    Q_INVOKABLE QVariant defaultValue(const QString &property) const;
    /// True if any setting of the group differs from its default.
    Q_INVOKABLE bool isModified() const;

Q_SIGNALS:
    void changed();

protected:
    SettingsGroup(QString name, QObject *parent);

    /// Must be called at the end of every subclass constructor, while all
    /// members still hold their initial values.
    void captureDefaults();

    /// Assigns and notifies, if the value actually differs.
    template<typename T>
    void assign(T &member, T value)
    {
        if (member == value)
            return;
        member = std::move(value);
        Q_EMIT changed();
    }

private:
    QString m_name;
    QVariantMap m_defaults;
};

} // namespace afterimage
