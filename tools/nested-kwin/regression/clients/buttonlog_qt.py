#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# buttonlog_qt.py TITLE LOGFILE — a PySide6 test window (app id org.pz.buttonlog)
# titled TITLE that appends one line per mouse button event it receives to
# LOGFILE: "press N" or "release N", N the Qt::MouseButton value (8 is Back).
# A probe reads the file to tell which button events reached the window. Run it
# without the nested session's QT_PLUGIN_PATH.
import sys

from PySide6.QtGui import QGuiApplication
from PySide6.QtWidgets import QApplication, QWidget

TITLE = sys.argv[1] if len(sys.argv) > 1 else "buttonlog"
LOG = sys.argv[2] if len(sys.argv) > 2 else "/dev/null"


class Window(QWidget):
    def _log(self, kind, event):
        with open(LOG, "a") as f:
            f.write(f"{kind} {int(event.button().value)}\n")

    def mousePressEvent(self, event):
        self._log("press", event)

    def mouseReleaseEvent(self, event):
        self._log("release", event)


app = QApplication([sys.argv[0]])
QGuiApplication.setDesktopFileName("org.pz.buttonlog")
win = Window()
win.setWindowTitle(TITLE)
win.resize(500, 400)
win.show()
app.exec()
