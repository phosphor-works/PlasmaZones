#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# dialog_gtk.py TITLE [W H] — a GTK4 test window (app id org.pz.dialog) whose
# caption is TITLE, with a non-modal 300x200 dialog captioned TITLE-dialog that
# is transient for it, so KWin keeps the dialog above the window. For the
# nested-KWin probes.
import sys

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gio, Gtk  # noqa: E402

TITLE = sys.argv[1] if len(sys.argv) > 1 else "parent"
WIDTH = int(sys.argv[2]) if len(sys.argv) > 2 else 500
HEIGHT = int(sys.argv[3]) if len(sys.argv) > 3 else 400


def on_activate(app):
    win = Gtk.ApplicationWindow(application=app, title=TITLE)
    win.set_default_size(WIDTH, HEIGHT)
    win.present()
    dialog = Gtk.Window(application=app, title=TITLE + "-dialog", transient_for=win, modal=False)
    dialog.set_default_size(300, 200)
    dialog.present()


app = Gtk.Application(application_id="org.pz.dialog", flags=Gio.ApplicationFlags.NON_UNIQUE)
app.connect("activate", on_activate)
app.run([])
