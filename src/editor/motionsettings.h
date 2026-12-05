#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

/**
 * Reads the Windows animation preference when the app regains focus.
 */
class MotionSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool reduced READ reduced NOTIFY changed)

public:
    explicit MotionSettings(QObject *parent = nullptr);
    bool reduced() const;

signals:
    void changed();

private:
    void refresh();
    bool m_reduced = false;
};
