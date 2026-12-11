#pragma once

#include <QImage>
#include <QString>
#include <QQuickImageProvider>

class ToplevelImageProvider : public QQuickImageProvider {
public:
    ToplevelImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
