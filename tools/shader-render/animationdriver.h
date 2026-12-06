// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QSize>
#include <QString>

#include <memory>

class QQuickItem;

namespace PhosphorAnimation {
class AnimationUniformExtension;
}

namespace PhosphorRendering {
class ShaderEffect;
}

namespace PlasmaZones::ShaderRender {

/// What the animation mode plays. The tool renders one leg of an animation
/// pack over a synthetic window, the way SurfaceAnimator attaches a pack to a
/// surface in the daemon.
struct AnimationDriveOptions
{
    bool enabled = false;
    /// iLegSeed of the leg, in [0, 1). The host draws it at random; the tool
    /// takes it from the command line, so two runs with one seed give the
    /// same frames and two seeds give the two patterns a pack draws.
    double legSeed = 0.0;
    /// Play the hide leg: iTime runs 1 to 0 and iIsReversed is set, the way
    /// SurfaceAnimator plays a close. Without it the tool plays the show leg.
    bool reverse = false;
};

/**
 * @brief One animation pack attached to a synthetic window.
 *
 * Builds the scene that SurfaceAnimator builds for a shader leg: a window
 * item, a live QQuickShaderEffectSource of it, and a ShaderEffect that
 * samples the source as uTexture0 with the AnimationUniformExtension tail.
 * The static configuration goes through PhosphorAnimationLayer's
 * applyEffectStaticConfig, the call that every production leg makes.
 */
class AnimationScene
{
public:
    AnimationScene();
    ~AnimationScene();

    /// Load the pack at @p metadataPath and build the scene under @p root,
    /// which covers @p canvas logical pixels. Returns false and logs the
    /// reason when the pack does not load.
    bool build(QQuickItem* root, const QSize& canvas, const QString& metadataPath, const AnimationDriveOptions& opts);

    /// The shader item that the scene renders. Null before build().
    PhosphorRendering::ShaderEffect* effect() const
    {
        return m_effect;
    }

    /// Set the leg progress for frame @p i of @p frameCount: iTime runs from
    /// the start of the leg to its end over the frames, both ends included.
    void applyFrame(int i, int frameCount);

private:
    AnimationDriveOptions m_opts;
    PhosphorRendering::ShaderEffect* m_effect = nullptr;
    std::shared_ptr<PhosphorAnimation::AnimationUniformExtension> m_ext;
};

} // namespace PlasmaZones::ShaderRender
