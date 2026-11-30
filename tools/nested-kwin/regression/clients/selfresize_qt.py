#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# selfresize_qt.py TITLE W H DELAY_MS: a PySide6 test window (app id org.pz.selfresize) that takes
# every size the compositor gives it, except once. DELAY_MS after it shows, it resizes itself to
# W x H with no configure, the way Zen Browser goes back to its saved size after it takes its
# first tile (#1333). It declares no minimum size. Run it without the nested session's
# QT_PLUGIN_PATH.
import sys

from PySide6.QtCore import QTimer
from PySide6.QtGui import QGuiApplication
from PySide6.QtWidgets import QApplication, QWidget

TITLE = sys.argv[1] if len(sys.argv) > 1 else "selfresize"
WIDTH = int(sys.argv[2]) if len(sys.argv) > 2 else 400
HEIGHT = int(sys.argv[3]) if len(sys.argv) > 3 else 300
DELAY = int(sys.argv[4]) if len(sys.argv) > 4 else 2500

app = QApplication([sys.argv[0]])
QGuiApplication.setDesktopFileName("org.pz.selfresize")
win = QWidget()
win.setWindowTitle(TITLE)
win.resize(WIDTH, HEIGHT)
QTimer.singleShot(DELAY, lambda: win.resize(WIDTH, HEIGHT))
win.show()
app.exec()
