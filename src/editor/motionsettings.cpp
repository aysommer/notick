#include "motionsettings.h"

#include <QGuiApplication>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

MotionSettings::MotionSettings(QObject *parent) : QObject(parent)
{
    refresh();
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            refresh();
    });
}

bool MotionSettings::reduced() const { return m_reduced; }

void MotionSettings::refresh()
{
#ifdef Q_OS_WIN
    BOOL enabled = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0)
        && m_reduced == bool(enabled)) {
        m_reduced = !enabled;
        emit changed();
    }
#endif
}
