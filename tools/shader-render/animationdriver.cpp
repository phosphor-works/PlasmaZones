// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "animationdriver.h"

#include <PhosphorAnimation/AnimationShaderEffect.h>
#include <PhosphorAnimation/AnimationShaderItemConfig.h>
#include <PhosphorAnimation/AnimationShaderRegistry.h>
#include <PhosphorAnimation/AnimationUniformExtension.h>
#include <PhosphorFsLoader/WatchedDirectorySet.h>
#include <PhosphorRendering/ShaderEffect.h>

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QPainter>
#include <QQuickPaintedItem>
#include <QVector4D>
#include <private/qquickshadereffectsource_p.h>

namespace PlasmaZones::ShaderRender {

Q_LOGGING_CATEGORY(lcAnimationDriver, "plasmazones.shader-render.animation")

namespace {

/// A fixed stand-in for a window: a title bar, a sidebar, text lines and a
/// few colored blocks. It has edges and detail in every region, so a pack
/// that cuts, warps or dissolves the window shows its pattern on it.
class SampleWindowItem : public QQuickPaintedItem
{
public:
    explicit SampleWindowItem(QQuickItem* parent)
        : QQuickPaintedItem(parent)
    {
        setAntialiasing(true);
    }

    void paint(QPainter* painter) override
    {
        const QRectF r = boundingRect();
        const qreal titleH = std::max<qreal>(r.height() * 0.08, 1.0);
        const qreal sideW = r.width() * 0.22;
        painter->fillRect(r, QColor(QStringLiteral("#eff0f1")));
        painter->fillRect(QRectF(0.0, 0.0, r.width(), titleH), QColor(QStringLiteral("#2a2e32")));
        painter->fillRect(QRectF(0.0, titleH, sideW, r.height() - titleH), QColor(QStringLiteral("#dcdfe3")));
        const QColor accents[] = {QColor(QStringLiteral("#3daee9")), QColor(QStringLiteral("#f67400")),
                                  QColor(QStringLiteral("#27ae60")), QColor(QStringLiteral("#9b59b6"))};
        const qreal lineH = std::max<qreal>(titleH * 0.35, 1.0);
        for (int i = 0; i < 4; ++i) {
            const qreal y = titleH + lineH * (1.5 + 2.5 * i);
            painter->fillRect(QRectF(sideW * 0.15, y, sideW * 0.7, lineH), accents[i]);
        }
        const qreal bodyX = sideW + r.width() * 0.05;
        const qreal bodyW = r.width() - bodyX - r.width() * 0.05;
        for (int i = 0; i < 10; ++i) {
            const qreal y = titleH + lineH * (2.0 + 2.0 * i);
            const qreal w = bodyW * (0.55 + 0.4 * ((i * 37) % 10) / 10.0);
            painter->fillRect(QRectF(bodyX, y, w, lineH * 0.8), QColor(QStringLiteral("#7f8c8d")));
        }
        const qreal blockY = titleH + lineH * 23.0;
        const qreal blockW = bodyW / 4.0;
        for (int i = 0; i < 4; ++i) {
            painter->fillRect(QRectF(bodyX + blockW * i + 2.0, blockY, blockW - 4.0, r.height() - blockY - lineH),
                              accents[i]);
        }
    }
};

} // namespace

AnimationScene::AnimationScene() = default;
AnimationScene::~AnimationScene() = default;

bool AnimationScene::build(QQuickItem* root, const QSize& canvas, const QString& metadataPath,
                           const AnimationDriveOptions& opts)
{
    using PhosphorAnimationShaders::AnimationShaderEffect;
    using PhosphorAnimationShaders::AnimationShaderRegistry;

    m_opts = opts;

    // Load the pack through the registry the daemon uses, from the family root
    // that holds the pack, so the paths, the shared include directories and the
    // default vertex stage resolve the way they do at run time.
    const QDir packDir = QFileInfo(metadataPath).absoluteDir();
    QDir familyRoot = packDir;
    if (!familyRoot.cdUp()) {
        qCWarning(lcAnimationDriver) << "animation pack" << packDir.path() << "has no parent directory";
        return false;
    }
    AnimationShaderRegistry registry;
    registry.addSearchPath(familyRoot.absolutePath(), PhosphorFsLoader::LiveReload::Off);
    const QString id = packDir.dirName();
    if (!registry.hasEffect(id)) {
        qCWarning(lcAnimationDriver) << "animation pack" << id << "did not load from" << familyRoot.absolutePath();
        return false;
    }
    AnimationShaderEffect effect = registry.effect(id);
    if (effect.vertexShaderPath.isEmpty()) {
        effect.vertexShaderPath = registry.defaultVertexShaderPath();
    }

    // The window sits in the middle of the canvas at 60 percent of its size, so
    // a surface-extent pack has screen around it to draw into.
    const QSizeF windowSize(canvas.width() * 0.6, canvas.height() * 0.6);
    const QPointF windowPos((canvas.width() - windowSize.width()) / 2.0, (canvas.height() - windowSize.height()) / 2.0);
    auto* window = new SampleWindowItem(root);
    window->setPosition(windowPos);
    window->setSize(windowSize);

    auto* source = new QQuickShaderEffectSource(root);
    source->setSourceItem(window);
    source->setLive(true);
    source->setHideSource(true);
    source->setSize(windowSize);
    // Off the canvas, as SurfaceAnimator parks it: the source only feeds the
    // shader and must not draw a second copy of the window.
    source->setPosition(QPointF(-1.0e6, -1.0e6));

    m_effect = new PhosphorRendering::ShaderEffect(root);
    m_ext = std::make_shared<PhosphorAnimation::AnimationUniformExtension>();
    m_effect->setUniformExtension(m_ext);
    PhosphorAnimationLayer::applyEffectStaticConfig(m_effect, effect, registry.sharedIncludePaths());
    m_effect->setShaderParams(AnimationShaderRegistry::translateAnimationParams(effect, {}));

    // The geometry that syncShaderGeometryNow gives each extent kind. The
    // window is the card, so the card rect in the texture is the identity.
    if (effect.fboExtentKind == AnimationShaderEffect::FboExtentKind::Surface) {
        m_effect->setPosition(QPointF(0.0, 0.0));
        m_effect->setSize(QSizeF(canvas));
        m_ext->setIAnchorPosInFbo(windowPos);
    } else {
        m_effect->setPosition(windowPos);
        m_effect->setSize(windowSize);
        m_effect->setIResolution(windowSize);
        m_ext->setIAnchorPosInFbo(QPointF(0.0, 0.0));
    }
    m_ext->setIAnchorSize(windowSize);
    m_ext->setIAnchorRectInTexture(QVector4D(0.0f, 0.0f, 1.0f, 1.0f));
    m_ext->setISurfaceScreenPos(QVector4D(static_cast<float>(windowPos.x()), static_cast<float>(windowPos.y()),
                                          static_cast<float>(canvas.width()), static_cast<float>(canvas.height())));

    m_effect->setIsReversed(opts.reverse);
    m_effect->setLegSeed(opts.legSeed);
    m_effect->setSourceItem(source);
    m_effect->setVisible(true);
    return true;
}

void AnimationScene::applyFrame(int i, int frameCount)
{
    if (!m_effect) {
        return;
    }
    const qreal progress = frameCount > 1 ? static_cast<qreal>(i) / (frameCount - 1) : 1.0;
    m_effect->setITime(m_opts.reverse ? 1.0 - progress : progress);
    m_effect->setIFrame(i);
}

} // namespace PlasmaZones::ShaderRender
