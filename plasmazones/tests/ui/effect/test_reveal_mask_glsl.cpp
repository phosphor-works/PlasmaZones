// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_reveal_mask_glsl.cpp
 * @brief The reveal mask of the Revealed Focused mode
 *        (plasmazoneseffect/revealmask.h) compiles in the dialects KWin
 *        compiles the window-animation stage in: GLSL ES 3.00 (KWin 6.8, also
 *        on a desktop context) and GLSL 1.40 (a KWin 6.7 desktop context). A
 *        compile error there is swallowed at run time and turns every window
 *        animation flat gray, and test_animation_shader_kwin_bake, which
 *        compiles the mask with every pack, needs a desktop OpenGL context
 *        that a headless run does not have. This test needs only glslang.
 *
 * The shader around the mask has the shape of KWin's stage: KWin's version
 * and precision lines, a stand-in for the color-management finalize block,
 * the mask, then a pack's main() that writes fragColor through
 * PHOSPHOR_FINALIZE_COLOR with vTexCoord and surfaceColor() in scope.
 */

#include "plasmazoneseffect/revealmask.h"

#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

namespace {

QString shaderFor(const QString& versionLines)
{
    return versionLines
        + QStringLiteral(
               "vec4 phosphorFinalizeColor(vec4 c) { return c; }\n"
               "#define PHOSPHOR_FINALIZE_COLOR(c) phosphorFinalizeColor(c)\n")
        + PlasmaZones::RevealMask::glsl()
        + QStringLiteral(
               "uniform sampler2D uTexture0;\n"
               "in vec2 vTexCoord;\n"
               "out vec4 fragColor;\n"
               "vec4 surfaceColor(vec2 uv) { return texture(uTexture0, uv); }\n"
               "void main() {\n"
               "    vec4 c = surfaceColor(vTexCoord) * 0.5;\n"
               "    fragColor = PHOSPHOR_FINALIZE_COLOR(c);\n"
               "}\n");
}

} // namespace

class TestRevealMaskGlsl : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void compiles_data()
    {
        QTest::addColumn<QString>("versionLines");
        QTest::newRow("gles-300") << QStringLiteral("#version 300 es\nprecision highp float;\n");
        QTest::newRow("glsl-140") << QStringLiteral("#version 140\n");
    }

    void compiles()
    {
        QFETCH(QString, versionLines);
        QString glslang = QStandardPaths::findExecutable(QStringLiteral("glslangValidator"));
        if (glslang.isEmpty()) {
            glslang = QStandardPaths::findExecutable(QStringLiteral("glslang"));
        }
        QVERIFY2(!glslang.isEmpty(), "glslangValidator or glslang is not on PATH");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("mask.frag"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write(shaderFor(versionLines).toUtf8());
        file.close();

        QProcess process;
        process.start(glslang, {path});
        QVERIFY(process.waitForFinished(30000));
        const QString output = QString::fromUtf8(process.readAllStandardOutput() + process.readAllStandardError());
        QVERIFY2(process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0, qPrintable(output));
    }

    // The uniform array has one entry for each cover the effect uploads.
    void declaresOneRectForEachCover()
    {
        const QString block = PlasmaZones::RevealMask::glsl();
        QVERIFY(block.contains(
            QStringLiteral("uniform vec4 pzCoverRects[%1];").arg(PlasmaZones::RaiseDecisions::MaxRevealCovers)));
        QCOMPARE(PlasmaZones::RevealMask::rectUniformName(2), QByteArrayLiteral("pzCoverRects[2]"));
    }
};

QTEST_GUILESS_MAIN(TestRevealMaskGlsl)
#include "test_reveal_mask_glsl.moc"
