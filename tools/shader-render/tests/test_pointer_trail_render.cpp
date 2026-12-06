// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// Renders the pinned windtrail pointer pack offscreen through the
// shader-render pipeline, with a sweep that slows down and stops, and checks
// how the trail ends (PlasmaZones#1445). The pack must fade its trail out. It
// must not cut it off in one frame when the filtered speed falls below the
// activation speed during the slowdown, which is how the pack ended a trail
// on a real hand stroke.
//
// The pure sweep arithmetic is checked first, with no GPU. The render needs a
// graphics API that QQuickRenderControl can start. Without one the test exits
// with 77, which ctest reports as skipped.

#include "../metadataloader.h"
#include "../pointerdriver.h"
#include "../renderer.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QTest>

#include <algorithm>
#include <cstdio>
#include <vector>

using namespace PlasmaZones::ShaderRender;

namespace {

/// Keeps every frame in memory.
class MemorySink : public FrameSink
{
public:
    bool writeFrame(const QImage& frame) override
    {
        frames.push_back(frame.convertToFormat(QImage::Format_RGBA8888));
        return true;
    }
    bool finalize() override
    {
        return true;
    }
    std::vector<QImage> frames;
};

/// The light that the trail adds over the renderer's clear colour (#31363b):
/// the sum over all pixels of the green and blue channels above it. The
/// default windtrail colour is cyan, so the ribbon raises both.
double trailEnergy(const QImage& frame)
{
    constexpr int kClearGreen = 0x36;
    constexpr int kClearBlue = 0x3b;
    double sum = 0.0;
    for (int y = 0; y < frame.height(); ++y) {
        const uchar* row = frame.constScanLine(y);
        for (int x = 0; x < frame.width(); ++x) {
            const uchar* px = row + 4 * x;
            sum += std::max(0, px[1] - kClearGreen) + std::max(0, px[2] - kClearBlue);
        }
    }
    return sum;
}

} // namespace

class TestPointerTrailRender : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void sweepTravel_fullSpeedWithoutStop()
    {
        PointerDriveOptions o;
        QCOMPARE(sweepTravelSeconds(o, 0.0), 0.0);
        QCOMPARE(sweepTravelSeconds(o, 1.25), 1.25);
    }

    void sweepTravel_slowsDownAndHolds()
    {
        PointerDriveOptions o;
        o.stopAt = 1.0;
        o.slowdownSeconds = 0.4;
        // Full speed up to the start of the slowdown.
        QCOMPARE(sweepTravelSeconds(o, 0.6), 0.6);
        // Half of the slowdown: 0.2 - 0.04 / 0.8 = 0.15.
        QCOMPARE(sweepTravelSeconds(o, 0.8), 0.75);
        // The whole slowdown travels half of its length, and the sweep then
        // stays where it stopped.
        QCOMPARE(sweepTravelSeconds(o, 1.0), 0.8);
        QCOMPARE(sweepTravelSeconds(o, 3.0), 0.8);
    }

    void sweepTravel_stopWithoutSlowdown()
    {
        PointerDriveOptions o;
        o.stopAt = 0.5;
        QCOMPARE(sweepTravelSeconds(o, 0.25), 0.25);
        QCOMPARE(sweepTravelSeconds(o, 0.9), 0.5);
    }

    void windtrail_fadesOutAfterSlowStop()
    {
        if (!Renderer::graphicsAvailable()) {
            m_environmentSkipped = true;
            QSKIP("QQuickRenderControl cannot start a graphics API here");
        }

        // The pinned packs, or the checkout that PHOSPHOR_SHADER_PACKS_DIR
        // names, as for the nested session and the schema gate. That is how a
        // pack change is checked before the pin moves.
        const QString checkout = qEnvironmentVariable("PHOSPHOR_SHADER_PACKS_DIR");
        const QString packsDir = checkout.isEmpty() ? QStringLiteral(PZ_SHADER_RENDER_POINTER_PACKS_DIR)
                                                    : QDir(checkout).filePath(QStringLiteral("packs/pointer"));
        const QString metadataPath = QDir(packsDir).filePath(QStringLiteral("windtrail/metadata.json"));
        QVERIFY2(QFileInfo::exists(metadataPath), qPrintable(metadataPath));

        RenderOptions opts;
        QVERIFY(loadShaderMetadata(metadataPath, opts.metadata));
        opts.metadataPath = QFileInfo(metadataPath).absoluteFilePath();
        opts.resolution = QSize(640, 360);
        opts.fps = 60;
        // The sweep stops at 0.5 s, and the pack's longest life is 1.4 s.
        constexpr double kStopAt = 0.5;
        opts.frameCount = 60 * 2;
        opts.pointer.enabled = true;
        opts.pointer.headingDegrees = 0.0;
        opts.pointer.speedPxPerSec = 700.0;
        // No click: the sweep starts at the centre at 0 s.
        opts.pointer.pressAt = -1.0;
        opts.pointer.releaseAt = -1.0;
        opts.pointer.cursorSprite = false;
        opts.pointer.stopAt = kStopAt;
        // A long slowdown: the speed is under the default activation speed
        // (120 px/s) for the last 50 ms before the stop, so the filtered speed
        // closes the gate of this frame before the pointer is at rest.
        opts.pointer.slowdownSeconds = 0.3;

        MemorySink sink;
        opts.sink = &sink;
        Renderer renderer;
        QCOMPARE(renderer.render(opts), 0);
        QCOMPARE(static_cast<int>(sink.frames.size()), opts.frameCount);

        std::vector<double> energy;
        energy.reserve(sink.frames.size());
        for (const QImage& frame : sink.frames) {
            energy.push_back(trailEnergy(frame));
        }
        const auto frameAt = [&](double seconds) {
            return static_cast<size_t>(seconds * opts.fps + 0.5);
        };

        // The trail is drawn while the pointer moves at full speed.
        const double fullSpeed = energy[frameAt(0.15)];
        QVERIFY2(fullSpeed > 0.0, "windtrail drew nothing at full speed");

        // At the stop and just after it the trail is still there.
        const size_t stopFrame = frameAt(kStopAt);
        for (size_t f = stopFrame; f <= stopFrame + 3; ++f) {
            QVERIFY2(energy[f] > 0.05 * fullSpeed,
                     qPrintable(QStringLiteral("frame %1 (%2 s after the stop) has %3 of the full-speed light, "
                                               "so the trail was cut off instead of fading")
                                    .arg(f)
                                    .arg((static_cast<double>(f) - static_cast<double>(stopFrame)) / opts.fps)
                                    .arg(energy[f] / fullSpeed)));
        }

        // It fades: from the stop until it is nearly gone, no frame loses more
        // than half of the light of the frame before it.
        for (size_t f = stopFrame + 1; f < energy.size(); ++f) {
            if (energy[f - 1] < 0.02 * fullSpeed) {
                break;
            }
            QVERIFY2(energy[f] >= 0.5 * energy[f - 1],
                     qPrintable(QStringLiteral("frame %1 dropped from %2 to %3 of the full-speed light")
                                    .arg(f)
                                    .arg(energy[f - 1] / fullSpeed)
                                    .arg(energy[f] / fullSpeed)));
        }

        // And it ends: nothing stays lit once the trail window has passed.
        QCOMPARE(energy.back(), 0.0);
    }

public:
    bool environmentSkipped() const
    {
        return m_environmentSkipped;
    }

private:
    bool m_environmentSkipped = false;
};

int main(int argc, char** argv)
{
    // The ctest environment forces the offscreen QPA, which has no GL context
    // on most machines. With PLASMAZONES_GPU_TESTS=1 and a display server, the
    // test uses that display instead, as test_surface_decoration_orientation
    // does. Point it at a nested KWin session, never at the live desktop. The
    // render stays offscreen and maps no window.
    if (qEnvironmentVariableIntValue("PLASMAZONES_GPU_TESTS") == 1
        && (!qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") || !qEnvironmentVariableIsEmpty("DISPLAY"))) {
        qunsetenv("QT_QPA_PLATFORM");
    }
    QGuiApplication app(argc, argv);
    TestPointerTrailRender tc;
    QTEST_SET_MAIN_SOURCE_PATH
    const int rc = QTest::qExec(&tc, argc, argv);
    // A QSKIP leaves qExec at 0, which ctest reports as passed. Report a run
    // with no graphics API as skipped.
    if (rc == 0 && tc.environmentSkipped()) {
        std::fprintf(stderr, "SKIP: no graphics API for QQuickRenderControl, the render was not checked\n");
        return 77;
    }
    return rc;
}

#include "test_pointer_trail_render.moc"
