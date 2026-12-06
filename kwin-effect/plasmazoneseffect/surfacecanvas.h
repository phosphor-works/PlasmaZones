// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// The canvas that a decorated window's composite is built on and presented on, and the
// screen damage that clears what it presented. Plain Qt geometry with no compositor in it,
// so that the unit tests can check the two against each other.

#include <QRect>
#include <QRectF>
#include <QSize>
#include <QtGlobal>

namespace PlasmaZones {

/// The padded canvas a decorated window's composite (and its backdrop) is built on.
///
/// ONE definition, because the backdrop MUST be texel-aligned with the composite it is
/// sampled beside — surface_backdrop.cpp said so in a comment and then re-derived the same
/// arithmetic from scratch to achieve it. The failure mode of a drift between the two is a
/// silently misaligned frost, which nothing would catch.
///
/// The scale is capped so a very large window on a very high-DPI output cannot ask for a
/// texture past the driver's limit; past the cap the canvas is pinned on its long axis and
/// captureScale drops, which is why captureScale is a cache key in its own right.
struct SurfaceCanvas
{
    QRectF logicalGeometry; ///< the window's expanded rect, inflated by the chain's padding
    qreal captureScale = 1.0; ///< the output scale, reduced if the cap bites
    QSize textureSize; ///< the canvas in device px — empty means "nothing to draw"
};

inline SurfaceCanvas surfaceCanvasFor(const QRectF& expandedOrFrame, qreal outerPadding, qreal outputScale)
{
    constexpr qreal kMaxSurfaceDim = 8192.0;
    SurfaceCanvas canvas;
    canvas.logicalGeometry = expandedOrFrame;
    canvas.logicalGeometry.adjust(-outerPadding, -outerPadding, outerPadding, outerPadding);
    canvas.captureScale = outputScale;
    // Cap against kMaxSurfaceDim - 1 so the outward device alignment below,
    // which can add at most one pixel per axis, still lands inside the cap.
    // Capping against the bare limit would let a window sized exactly at it
    // round up to kMaxSurfaceDim + 1 and blow the guard this exists to be.
    constexpr qreal kMaxAlignedDim = kMaxSurfaceDim - 1.0;
    const qreal longestPx = qMax(canvas.logicalGeometry.width(), canvas.logicalGeometry.height()) * canvas.captureScale;
    if (longestPx > kMaxAlignedDim) {
        canvas.captureScale *= kMaxAlignedDim / longestPx;
    }
    // DEVICE-ALIGN the canvas: snap the padded rect outward to the device
    // pixel grid at captureScale, and size the texture from that aligned
    // device rect. The old `(logicalSize * scale).toSize()` truncated, and the
    // origin was never aligned at all — on a fractional scale (1.5x: any odd
    // logical coordinate) the composite's texel grid sat a sub-pixel off the
    // device grid AND at a slightly wrong density, so every decorated window
    // was bilinearly resampled at present time, permanently (discussion
    // #868). Alignment makes the capture viewport's texels 1:1 with device
    // pixels; apply() presents the composite on this same canvasGeo, and with
    // vertex snapping Round at rest the quad corners land exactly on the
    // aligned device coordinates. Same lesson desktoptransitioncapture.cpp
    // learned with deviceSize(): round the way KWin rounds, once, and carry
    // the rounded rect everywhere — canvasGeo is the SSOT that carries it.
    const QRect alignedDevice =
        QRectF(canvas.logicalGeometry.x() * canvas.captureScale, canvas.logicalGeometry.y() * canvas.captureScale,
               canvas.logicalGeometry.width() * canvas.captureScale,
               canvas.logicalGeometry.height() * canvas.captureScale)
            .toAlignedRect();
    canvas.logicalGeometry =
        QRectF(alignedDevice.x() / canvas.captureScale, alignedDevice.y() / canvas.captureScale,
               alignedDevice.width() / canvas.captureScale, alignedDevice.height() / canvas.captureScale);
    canvas.textureSize = alignedDevice.size();
    return canvas;
}

/// The logical rect to damage at screen level, on top of the damage that KWin gives the
/// window itself, so that the screen drops all that the composite of a decorated window
/// presented. @p expandedOrFrame is the rect that the canvas is built from. Empty only for an
/// empty rect.
///
/// KWin damages a window at its rect at the rounded device position (Item::paintedDeviceArea
/// in KWin 6.8). The composite can reach past that rect in two ways:
///
/// - A padded chain paints a margin band outside the window rect.
/// - surfaceCanvasFor snaps the canvas outward to the device grid. At a fractional origin,
///   which an interactive move gives on every pointer event, the canvas is one device pixel
///   wider and taller than the rect that KWin damages.
///
/// The second way applies to an unpadded chain too. When the effect damaged only padded
/// chains, each frame of a drag left the edge of the composite on screen: a one-pixel trail
/// of the border behind the window (PlasmaZones#1453).
///
/// The result is the canvas widened by one device pixel. The canvas is already snapped
/// outward, and the extra pixel covers the vertex rounding of the present quad. The scale is
/// windowSurfaceScale, the one that the canvas is pinned to.
inline QRectF surfaceScreenDamage(const QRectF& expandedOrFrame, int outerPadding, qreal outputScale)
{
    if (expandedOrFrame.isEmpty()) {
        return {};
    }
    const QRectF canvas = surfaceCanvasFor(expandedOrFrame, qMax(outerPadding, 0), outputScale).logicalGeometry;
    const qreal devicePx = 1.0 / qMax(outputScale, 0.001);
    return canvas.adjusted(-devicePx, -devicePx, devicePx, devicePx);
}

} // namespace PlasmaZones
