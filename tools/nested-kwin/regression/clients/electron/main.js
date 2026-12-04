// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Test client for #1387: an Electron window, shown the way the given mode says.
// argv: CAPTION MODE (plain | deferred | maximized | splash)
const { app, BrowserWindow } = require('electron');
const args = process.argv.filter(a => !a.startsWith('--')).slice(process.defaultApp ? 2 : 1);
const caption = args[0] || 'e1';
const mode = args[1] || 'plain';
app.whenReady().then(() => {
  const opts = { width: 800, height: 600, title: caption, show: mode !== 'deferred' && mode !== 'maximized' };
  if (mode === 'splash') {
    const s = new BrowserWindow({ width: 300, height: 350, frame: false, resizable: false, title: caption + '-splash' });
    s.loadURL('data:text/html,<title>' + caption + '-splash</title>splash');
    setTimeout(() => { s.close(); open(); }, 1500);
    return;
  }
  open();
  function open() {
    const w = new BrowserWindow({ ...opts, show: mode === 'splash' ? true : opts.show });
    w.on('page-title-updated', e => e.preventDefault());
    w.loadURL('data:text/html,<title>' + caption + '</title>' + caption);
    if (mode === 'deferred') w.once('ready-to-show', () => w.show());
    if (mode === 'maximized') w.once('ready-to-show', () => { w.maximize(); w.show(); });
  }
});
app.on('window-all-closed', () => app.quit());
