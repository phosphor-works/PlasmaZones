// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The screen damage of a decorated window (surfacecanvas.h) must cover the whole canvas that
// its composite is presented on. KWin damages a moved window only at its rect at the rounded
// position, and the canvas is snapped outward to the device grid, so at a fractional origin
// the canvas is one device pixel wider and taller than that rect. When the effect does not
// damage that pixel, each frame of a drag leaves the edge of the composite (the border) on
// the screen (PlasmaZones#1453).

#include "plasmazoneseffect/surfacecanvas.h"

#include <QTest>

using PlasmaZones::surfaceCanvasFor;
using PlasmaZones::surfaceScreenDamage;

class TestSurfaceScreenDamage : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void damageCoversPresentedCanvas_data()
    {
        QTest::addColumn<QRectF>("rect");
        QTest::addColumn<int>("padding");
        QTest::addColumn<qreal>("scale");

        const QList<QPointF> origins{{100.0, 50.0}, {100.3, 50.7}, {100.5, 50.5}, {1234.56, 789.12}, {-20.4, 0.6}};
        const QList<qreal> scales{1.0, 1.25, 1.5, 2.0};
        const QList<int> paddings{0, 4, 12};
        for (const QPointF& origin : origins) {
            for (const qreal scale : scales) {
                for (const int padding : paddings) {
                    const QByteArray name = QByteArray::number(origin.x()) + ',' + QByteArray::number(origin.y())
                        + " scale " + QByteArray::number(scale) + " pad " + QByteArray::number(padding);
                    QTest::newRow(name.constData()) << QRectF(origin, QSizeF(750.0, 510.0)) << padding << scale;
                }
            }
        }
    }

    void damageCoversPresentedCanvas()
    {
        QFETCH(QRectF, rect);
        QFETCH(int, padding);
        QFETCH(qreal, scale);

        const QRectF canvas = surfaceCanvasFor(rect, padding, scale).logicalGeometry;
        const QRectF damage = surfaceScreenDamage(rect, padding, scale);
        QVERIFY2(damage.contains(canvas),
                 qPrintable(QStringLiteral("canvas (%1, %2 %3x%4) is not inside the damage (%5, %6 %7x%8)")
                                .arg(canvas.x())
                                .arg(canvas.y())
                                .arg(canvas.width())
                                .arg(canvas.height())
                                .arg(damage.x())
                                .arg(damage.y())
                                .arg(damage.width())
                                .arg(damage.height())));
    }

    void emptyRectHasNoDamage()
    {
        QVERIFY(surfaceScreenDamage(QRectF(), 0, 1.0).isEmpty());
        QVERIFY(surfaceScreenDamage(QRectF(), 8, 1.5).isEmpty());
    }
};

QTEST_APPLESS_MAIN(TestSurfaceScreenDamage)

#include "test_surface_screen_damage.moc"
