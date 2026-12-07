// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QtGlobal>

#include <cstdio>
#include <string>
#include <vector>

#include <unistd.h>

namespace PlasmaZones::ShaderRender::TestSupport {

/**
 * @brief Give a render test a private X server, so that it can render on Vulkan.
 *
 * The offscreen QPA, which the ctest environment forces, cannot make a Vulkan
 * instance. When ctest names xvfb-run in PLASMAZONES_XVFB_RUN, the test
 * starts itself again under it, with an X server of its own, and uses the xcb
 * QPA there. The render stays offscreen and maps no window, so a GPU or
 * lavapipe does the work, and the test never connects to the display of the
 * session that runs ctest. Call it first in main(), before QGuiApplication.
 *
 * @return -1 when the test goes on in this process, else the exit status of
 *         a failed exec.
 */
inline int runOnPrivateXDisplay(int argc, char** argv)
{
    const QByteArray xvfbRun = qgetenv("PLASMAZONES_XVFB_RUN");
    if (!xvfbRun.isEmpty() && qEnvironmentVariableIntValue("PLASMAZONES_PRIVATE_X_DISPLAY") == 0) {
        qputenv("PLASMAZONES_PRIVATE_X_DISPLAY", QByteArrayLiteral("1"));
        std::vector<std::string> args{xvfbRun.toStdString(), "-a"};
        for (int i = 0; i < argc; ++i) {
            args.emplace_back(argv[i]);
        }
        std::vector<char*> execArgs;
        for (std::string& arg : args) {
            execArgs.push_back(arg.data());
        }
        execArgs.push_back(nullptr);
        ::execv(xvfbRun.constData(), execArgs.data());
        std::perror("execv xvfb-run");
        return 1;
    }
    if (qEnvironmentVariableIntValue("PLASMAZONES_PRIVATE_X_DISPLAY") == 1 && !qEnvironmentVariableIsEmpty("DISPLAY")) {
        qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("xcb"));
    }
    return -1;
}

} // namespace PlasmaZones::ShaderRender::TestSupport
