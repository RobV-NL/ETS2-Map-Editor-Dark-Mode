# v0.9.1 installer beta acceptance checklist

Use a backed-up test map. Record Windows build, ETS2 version, DPI, GPU and pass/fail (no personal details). Do not publish as stable until tested.

- [ ] `package.cmd` succeeds and produces setup, portable ZIP and SHA256SUMS.txt.
- [ ] Install on a clean Windows 11 x64 PC (Intel/AMD) with a standard account and no Visual Studio or Inno Setup.
- [ ] On a fresh install, choose a writable dedicated folder on another drive; verify files and shortcuts point to it, and verify a subsequent upgrade displays the destination page with that path preselected. Try choosing a different folder on an upgrade (must block until the old copy is uninstalled), then test uninstall and reinstall to another drive.
- [ ] Verify the portable ZIP and new installation contain no extra information file; an in-place upgrade removes the obsolete file and shortcut.
- [ ] Setup and desktop shortcut show the new icon; Start menu and Installed apps entries work.
- [ ] No changes to original game files or Steam launch options; no forced shutdown or elevation.
- [ ] Start launcher, open editor through normal Steam workflow; set Content Browser Settings > Color scheme > Dark.
- [ ] Verify approved rendering: toolbar, status, item/node/brush/Find dialogs, all splitters, scrollbars, empty preview, search, unsaved map title, UI map and untouched Weather Editor.
- [ ] Select Windows startup, shut down and turn on PC; confirm launcher starts in tray.
- [ ] Try running setup with ETS2 open; save work first. Setup must block, not terminate the game. Repeat with launcher in tray.
- [ ] Change a harmless config preference, upgrade by running setup again with both applications closed; verify config.ini, launcher.ini and startup remain unchanged, and only one Installed apps entry exists.
- [ ] Test portable-to-installed migration with startup disabled in old copy first.
- [ ] Uninstall while launcher is open (must block), then close and uninstall; verify shortcut/program files removed, startup removed only if it points to installed copy, config and diagnostics retained, ETS2 unaffected.
- [ ] Portable ZIP runs from a writable path containing spaces and non-ASCII characters, no developer tools.
- [ ] Test multiple DPI settings and Steam on another drive; test normal gameplay and editor restarts.
- [ ] Check security warnings and review signing options; never instruct users to disable antivirus.

The 0.9.0 launcher startup and v0.8.30 theme were confirmed on the original developer PC. The above installer tests are not yet confirmed.

- [ ] On a disposable test install, close both programs, delete only the test installation files manually, rerun setup, and select another writable folder. Stale registration must not block relocation. Test again with one binary or the uninstaller still present; relocation must remain blocked.
