<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- BEGIN shared: tools/sync writes this block from workspace/sync/claude-header.md. Change it there. -->
# PlasmaZones

This file has two parts. The rules that every phosphor-works repository follows come first, from the conventions of
the workspace repository, imported below. The sections after them belong to this repository only: what it is, its
layout, how to build and test it, and its own rules, code, skills and agents, and links to the other repositories.
A section here does not repeat a convention. When a section and the conventions disagree, change one of them so
that they agree.

The Claude Code tooling comes from the plugins that `.claude/settings.json` enables and `workspace/tools/setup`
installs. The `phosphor-works` plugin has the command guard, the shared skills (`phosphor-works:build`, `debug`,
`code-audit`, `record-lesson`, `new-repo`), the shared reviewers, and the lesson index, which adds the lessons that
fit each prompt.

@../workspace/claude/conventions.md
<!-- END shared -->

## Overview

PlasmaZones: window snapping, tiling and scrolling for KDE Plasma. Qt6, KF6, Kirigami, C++20, Wayland-only.

PlasmaZones is the window placement app of the phosphor-works suite. It builds on phosphor-libs and
phosphor-engine-libs (see Other repositories). Its app IDs are:

| App ID | Program |
| --- | --- |
| `org.phosphor_works.PlasmaZones` | `plasmazonesd`, the daemon |
| `org.phosphor_works.PlasmaZones.Editor` | `plasmazones-editor`, the layout editor |
| `org.phosphor_works.Facet` | `plasmazones-settings`, the settings app |

Its D-Bus interfaces are under `org.phosphor_works.*` (for example `org.phosphor_works.Placement.Snap`).

### Placement modes
Three mutually exclusive modes. Each screen runs exactly one, resolved per (screen, desktop, activity):
- **Snapping**: drag a window with a modifier held, drop it into a user-drawn zone. Engine: `libs/phosphor-snap-engine` in phosphor-engine-libs. Artifacts: layouts (`data/layouts` in phosphor-engine-libs, user copies in `~/.local/share/phosphor-works/layouts/`).
- **Tiling**: windows place themselves via a scripted algorithm. Engine: `libs/phosphor-tile-engine` in phosphor-engine-libs, running Luau through `phosphor-tiles` / `phosphor-scripting`. Artifacts: algorithms (`data/algorithms/*.luau` in phosphor-engine-libs).
- **Scrolling**: windows form columns on an endless strip, modeled on niri. Engine: `libs/phosphor-scroll-engine` in phosphor-engine-libs. Artifacts: templates (`data/scrolling-templates` in phosphor-engine-libs).

The bundled layouts, algorithms and templates are phosphor-engine-libs' data, which that tree installs when PlasmaZones adds it. A change to one is a phosphor-engine-libs PR followed by a pin bump here. The tests read them through `P_ENGINE_DATA_DIR`, the schema gate and the `engine-data-prose` rule from the pinned tree (`PHOSPHOR_ENGINE_LIBS_DIR=<checkout>` for a local one), and CI's `luau-analyze` job checks the pinned algorithms.

Shared placement policy lives in `libs/phosphor-engine` in phosphor-engine-libs. A verdict from one mode never gates another. See the float-is-per-mode invariant, written up at `libs/phosphor-engine/include/PhosphorEngine/WindowPlacement.h` there (each engine keeps its own float slot and state, independent of the others). When adding a cross-cutting feature, check whether all three modes need an arm before calling it done.

### Links
- Documentation: https://phosphor-works.org/plasmazones/
- Repository: https://github.com/phosphor-works/PlasmaZones
- Issues: https://github.com/phosphor-works/PlasmaZones/issues

## Layout

| Folder | Contents |
| --- | --- |
| `plasmazones/src/` | The programs and their libraries: `daemon/` (`plasmazonesd`, the KWin host of phosphor-engine-libs' engine runtime), `editor/` (the layout editor), `settings/` (the settings app), `dbus/` (the D-Bus adaptors, the `plasmazones_dbus` library), `core/`, `config/` and `common/` (PlasmaZones' own helpers), `shaderpreview/` (the shader preview host) |
| `plasmazones/qml/` | The QML of the editor (`editor/`) and of the settings app (`settings/`). Each file keeps its old resource path through `QT_RESOURCE_ALIAS`, and every file is listed in its `qt_add_qml_module` |
| `plasmazones/kwin-effect/` | The KWin effect (C++): overlays, decorations, tab indicators and transitions |
| `plasmazones/kcm/` | The System Settings module, a launcher of the settings app |
| `plasmazones/tests/` | The Qt Test suite |
| `plasmazones/data/` | The desktop entries, the AppStream metadata, the systemd user unit and the D-Bus activation file, the What's New list, the placement host descriptor, the schema of `whatsnew.json`, the D-Bus interface XML (`dbus/`) and the Qt translation files (`translations/`) |
| `cmake/` | `PlasmaZonesDependencies.cmake`, which pins the libraries, the branding release and the shader packs, and the CPack, translation and uninstall modules |
| `tools/` | The developer tools that build with `PLASMAZONES_BUILD_TOOLS` (`shader-render`, `settings-schema-dump`), the repository checks (`check-conventions.py`, `validate-json-schemas.py`), the nested KWin harness (`nested-kwin/`), and `plasmazones-report.sh`, which installs as `plasmazones-report` |
| `nix/` | The Nix recipe and modules that `flake.nix` imports |
| `docs/` | The user documents, the D-Bus reference and the architecture decisions |
| `LICENSES/` | The license texts. `REUSE.toml` licenses the files that cannot hold a header |

App icons, shader packs and animation curves are not in this tree. The icons install from the pinned branding
release, and the packs and curves from the pinned phosphor-shader-packs commit. The pack checker
`phosphor-pack-validate` builds from the pinned phosphor-engine-libs tree.

### Targets and build options

- `qt_add_qml_module()` lists every QML file of a module. A QML file that is not listed gives a "not a type" error
  at run time.
- `PLASMAZONES_USE_KDE_FRAMEWORKS=OFF` is a portable build without the KWin effect, the KCM and dynamic workspaces, which
  compile out under the `PLASMAZONES_USE_KDE_FRAMEWORKS` define. It still needs KF6 `Kirigami` for the settings app
  (`plasmazones/src/settings/CMakeLists.txt`). With `ON`, the build also needs `KCMUtils`, `GlobalAccel`,
  `ColorScheme` (KColorScheme in the KWin effect) and `Config` (kwinrc for dynamic workspaces). `Activities` is
  optional in both modes. Only phosphor-engine-libs' `phosphor-workspaces` looks it up.
- The pluggable backends are `PhosphorConfig::IBackend`, `PhosphorShortcuts::IBackend` and `IWallpaperProvider`.

| Option | Default | Effect |
| --- | --- | --- |
| `PLASMAZONES_USE_KDE_FRAMEWORKS` | `ON` | Builds the KDE integration: the KWin effect, the KCM and dynamic workspaces |
| `PLASMAZONES_BUILD_KWIN_EFFECT` | `ON` | Builds the KWin effect, which needs KWin 6.7 or later. Only with `PLASMAZONES_USE_KDE_FRAMEWORKS` |
| `PLASMAZONES_BUILD_TOOLS` | `OFF` | Builds the developer tools in `tools/`. Every preset turns it on |
| `PLASMAZONES_INSTALL_SHADER_RENDER_TOOL` | `OFF` | Installs `plasmazones-shader-render`. Only with `PLASMAZONES_BUILD_TOOLS` |
| `PLASMAZONES_INSTALL_SHADER_PACKS` | `ON` | Installs the shader packs and curves. A distribution that packages phosphor-shader-packs turns it off |
| `PLASMAZONES_UNITY_BUILD` | `ON` | In a superbuild, builds this tree and the libraries it adds as unity. As the top-level project, the switch is `CMAKE_UNITY_BUILD` |
| `ENABLE_PCH` | `ON` | Uses precompiled headers |
| `PLASMAZONES_ENABLE_LTO` | `ON` | Uses link-time optimization in a `Release` build |

## Build and test

```bash
cmake --workflow --preset dev                                  # configure into build/, build, test
ctest --test-dir build --output-on-failure --no-tests=error -R <name>   # one test
```

- Follow `phosphor-works:build`, then `plasmazones:build`, for the memory cap, the jobs, the warning check and the
  non-unity gate. The presets turn on `BUILD_TESTING` and `PLASMAZONES_BUILD_TOOLS`. A build dir that you configure
  without a preset and without `-DBUILD_TESTING=ON` has no tests, and plain `ctest` then reports success.
- CI calls the shared C++ CI of the workspace repository with the `dev` preset, and a `PLASMAZONES_USE_KDE_FRAMEWORKS=OFF` job.
- The `shader_validate_animations`, `shader_validate_surface` and `shader_validate_pointer` tests need
  `glslangValidator` or `glslang`, and fail when neither is on `PATH`. On x86-64 Linux, the configure fetches the
  pinned glslang release and puts it on the `PATH` of those tests. Anywhere else, install the distribution's glslang
  package.
- ECM registers the `appstreamtest` test only when `appstreamcli` (the `appstream` package) is present at configure
  time. Without it, `ctest -R ^appstreamtest$ --no-tests=error` fails. Install it, then configure again.
- `cmake/PlasmaZonesDependencies.cmake` pins phosphor-libs, phosphor-engine-libs, phosphor-components, the branding
  release, the shader packs and glslang (version, URL, file and SHA-256). The first configure downloads them with
  CPM into `.cache/cpm`. For an offline build, pass `-DPHOSPHOR_DEPS_ARCHIVES=<dir>`, and fill that dir with
  `cmake -DPHOSPHOR_DEPS_FETCH=<dir> -P cmake/PlasmaZonesDependencies.cmake`.
- The `Makefile` keeps what the presets do not do: `install`, `post-install` (refreshes the KDE service cache after
  an install by the user), `uninstall`, `run-editor`, `run-daemon` and `format`. The install rules declare no
  `COMPONENT`. `DESTDIR=/tmp/stage cmake --install build` stages the whole tree without root.
- On macOS, build in Docker: `docker build -t plasmazones-build .`, then
  `docker run --rm -v "$PWD":/src plasmazones-build` builds and runs ctest.

### Conventions checker

`tools/check-conventions.py` checks the rules of this file that a script can decide: the SPDX headers and the
license split, `PhosphorI18n::tr()` over `i18n()` in C++, `ConfigDefaults::` accessors over inline config paths,
`.pragma library` in the first 128 bytes of a QML `.js` library, the writing rules on the user-facing text that it
can reach, the DEP-5 file of the recipes (`dep5`), the archive pins of every recipe (`dep-pins`, in
`tools/conventions_dep_pins.py`) and the shared description of a chain-resolved shader parameter
(`tools/conventions_shared_text.py`). It runs on pre-commit for the staged files and in CI for the whole tree.

```bash
python3 tools/check-conventions.py              # the whole tree
python3 tools/check-conventions.py --list-rules
python3 tools/check-conventions.py --selftest
```

- The `dep5`, `dep-pins` and `recipe-prose` rules read the recipes in `plasmazones/` of the packaging repository,
  from `PLASMAZONES_PACKAGING_DIR`, else from `../packaging`. A whole-tree run without either reports a finding.
  The pre-commit run skips them, and CI checks out the packaging branch of the same name when there is one.
- The prose rule reaches the data JSON, `tr()` and `i18n()`, the settings schema descriptions, `.desktop`, AppStream,
  the Nix recipe, the workflows, the recipes (`recipe-prose`), the algorithm `.luau` files and the body of each
  `CHANGELOG.md` entry. Review covers the rest: the bold title of an entry, the "Label: payload" colon, rule-of-three
  lists, "not just X, but Y", and a semicolon between clauses in the past tense.
- A path that a rule cannot read as text gets one `[unreadable]` finding with the errno. `--rules` cannot turn this
  check off.

### Tests

- Qt Test: `QTEST_MAIN`, `QCOMPARE`, `QVERIFY`.
- Test behavior, not implementation. Mock D-Bus for daemon tests.
- Cover the edge cases: empty zones, overlapping zones, invalid coordinates.

## Rules

### Licenses

- The app (`plasmazones/**`, `tools/**`) is `GPL-3.0-or-later`. `cmake/PlasmaZonesDependencies.cmake` is
  `LGPL-2.1-or-later`, and the configuration files and the AppStream metadata are `CC0-1.0`.
- JSON has no comment syntax. Never add a header to a `.json` file: it makes the file invalid. `REUSE.toml` licenses
  the JSON data, the translations and the other files that cannot hold a header. Add a new one there.
- The release recipes declare the license and holder of each file in `debian/copyright` of the packaging repository.
  The `dep5` rule reports a file whose header and declaration differ.
- No shader pack is in this tree. phosphor-shader-packs licenses each pack with REUSE.

### User-facing text
The writing rules of the conventions apply to every surface a user reads: `description`/`name` fields in `plasmazones/data/**/*.json`, in the pack and curve metadata of phosphor-shader-packs (checked from here by `pack-data-prose`) and in the bundled layouts and scrolling templates of phosphor-engine-libs, `plasmazones/data/whatsnew.json` highlights, the `description` fields of the bundled `.luau` algorithms (in phosphor-engine-libs, checked from here by `engine-data-prose`), `CHANGELOG.md` entries, the `.desktop` `Name`/`GenericName`/`Comment` fields, AppStream `.metainfo.xml` summaries and descriptions, packaging descriptions (pkgdesc / Summary / %description / Debian Description in `plasmazones/` of the packaging repository, through `recipe-prose`, and Nix meta in `nix/`), and every translatable string (`PhosphorI18n::tr()`, QML `i18n()`/`i18nc()`). App icons live in the branding repo, which checks their `<desc>` prose itself (`scripts/check.py`).

The surfaces above are the ones `check-conventions.py` reaches. The rest of the text goes through review. `README.md` and older documents still use em dashes as structure.

- A literal typographic separator between two nouns is acceptable (e.g. the `%1 — %2` Layout/Zone display format) and so are settings-path breadcrumbs (e.g. `Settings → Snapping`).

### No ad-hoc backwards compatibility
- NEVER add migration code for individual renamed keys or deprecated settings within the same schema version
- If a setting is renamed or restructured within a version, use the new key. Old values are dropped
- Users get the default value if their config does not have the current key. This is acceptable
- NEVER write empty strings to "clear" obsolete keys on save
- NEVER read from a fallback/legacy group when the primary group is empty
- Rationale: ad-hoc migration code is write-once, test-forever complexity that rots and never gets removed

### Schema version migrations (ConfigSchemaVersion bumps)
- Schema version migrations (`migrateV1ToV2`, etc.) are the one exception. Each lives in its own `configmigration_v<N>.cpp`, named for the version it produces. The `MigrationStep` registry and `ensureJsonConfig()` are in `configmigration.cpp`
- Each version bump gets exactly one migration function + one `MigrationStep` registry entry
- Migration functions transform the entire JSON root in-place and stamp the new `_version`
- v1 group/key accessors in `configkeys.h` (prefixed `v1*`) exist ONLY for migration code readability
- The migration chain runs automatically via `ensureJsonConfig()` on startup
- NEVER add per-key fallback reads outside of migration functions. That is ad-hoc migration

### Security
- Validate user input at system boundaries
- Sanitize file paths to prevent directory traversal

### D-Bus
- The daemon adaptors are hand-written `QDBusAbstractAdaptor` subclasses in `plasmazones/src/dbus`, kept in sync with the installed `plasmazones/data/dbus/*.xml`. Only the shell service libraries generate theirs with `qt6_add_dbus_adaptor()`
- Use `QDBusConnection::sessionBus()`. Keep methods simple. Use `QVariantMap` for complex data

## Code

### C++ naming
- Struct POD fields: `camelCase` (no prefix)
- Constants: `PascalCase` (class) / `UPPER_SNAKE` (global)
- Signals: past tense (`layoutChanged`)
- Slots: action verb (`saveLayout`)

### C++ core rules
- `namespace PlasmaZones`. The engine runtime is `namespace PhosphorEngineRuntime` and lives in phosphor-engine-libs (`libs/phosphor-engine-runtime`, included as `<PhosphorEngineRuntime/X.h>`): the settings model, the core, the tracker and drag resolver, the services, the overlays and controllers, and the `EngineRuntime` hub plasmazonesd hosts. What stays in `core/` and `config/` is PlasmaZones' own (`supportreport`, `translationloader`, `singleinstanceservice`, `modifierutils`, `dbusvariantutils`, `settingsvaluelabels`, `version.h`), `namespace PlasmaZones`. PlasmaZones code sees the runtime unqualified through `common/engineruntimenamespace.h`. Forward-declare a runtime type in `namespace PhosphorEngineRuntime`, never in `PlasmaZones` (that declares a different, incomplete type)
- `Q_OBJECT`, `Q_PROPERTY` with READ/WRITE/NOTIFY
- Forward declare in headers. Group includes: own header → project → KDE → Qt
- `PLASMAZONES_EXPORT` on public API classes in `plasmazones/src/**`, where `plasmazones_shaderpreview` and `plasmazones_dbus` (the adaptors in `src/dbus`) each carry their own. A phosphor library uses its OWN `PHOSPHOR<LIB>_EXPORT`. Writing `PLASMAZONES_EXPORT` into a phosphor lib header names an undefined macro.
- Never copy QObjects.

### Qt6 string literals
- Use `QStringLiteral()` for MIME types too.
- NEVER use raw `"string"` with QString/QJsonObject. The top-level CMakeLists defines `QT_NO_CAST_FROM_ASCII`, so this is a compile error, not a convention

### QUuid convention
- `toString()` (with braces) everywhere, except in filesystem paths, which use `WithoutBraces`

### QML style
- Kirigami, QtQuick.Controls/Layouts
- Components/files: `PascalCase.qml`
- IDs/props/functions: `camelCase`
- Use `Kirigami.Theme` for colors, `Kirigami.Units` for spacing. Never hardcode them
- Zone IDs (QUuid), never indices
- `Accessible.name` on interactive elements
- A `PascalCase.js` library must declare `.pragma library` within the first 128
  BYTES. `qt_add_qml_module` scans only that far, and past it Qt emits an author
  warning claiming the file is re-evaluated per importing document. Machine-checked
  by the `js-pragma` rule.

### Architecture
- Service-oriented with DI via constructor (the editor's `ILayoutService`, `ZoneManager`, `SnappingService` are the reference shape)
- Placement runs in phosphor-engine-libs' engine runtime (`EngineRuntime`) behind the three engines above, hosted by the daemon. The KWin effect draws overlays, decorations, and tab indicators
- Business logic in C++, UI in QML. Controllers bridge them through `Q_PROPERTY`
- Zone IDs everywhere, never indices
- JSON persistence in `~/.local/share/phosphor-works/layouts/` with relative geometry (0.0–1.0)
- Wayland only (custom layer-shell QPA plugin for overlays). XWayland windows are handled within the Wayland session

### i18n
- C++: `PhosphorI18n::tr()`. Never `KLocalizedString`/`i18n()`/`i18nc()` in C++
- QML: `i18n()` / `i18nc()` (via `PhosphorLocalizedContext`)
- Extract: `cmake --build build --target update-ts`

### Settings architecture
- `ISettings` interface → `Settings` class → `PhosphorConfig::Store` over a pluggable `PhosphorConfig::IBackend` (default `JsonBackend`: `~/.config/phosphor-works/plasmazones/config.json`)
- `ConfigDefaults` for all default values. The old `.kcfg` schema files were removed from the repo
- PlasmaZones' own choices about KWin and its own process (the per-output desktops consent, the stock-shortcut takeover, the Rendering group's graphics API and GPU pin) are not engine settings: `plasmazones/src/common/hostsettings.{h,cpp}` declares them through the host settings extension (`HostSettingsExtension`, installed by `initPlasmaZonesHost()` at the top of every main), and `HostSettings` serves them (the daemon adds the ones the D-Bus settings registry serves with `SettingsService::registerHostSetting`). A new KWin-only or plasmazonesd-only setting goes there, not through the steps below
- Editor settings: separate, in `EditorController` (separate process)

### Adding a setting
Use the `plasmazones:add-setting` skill, which carries the full worked example. An engine setting lives in phosphor-engine-libs' engine runtime (`libs/phosphor-engine-runtime`, the settings model PlasmaZones links), so adding one is a phosphor-engine-libs PR followed by a pin bump here (see Other repositories). Summary, with paths in that library:

1. `include/PhosphorEngineRuntime/ConfigDefaults<Area>.h`: static default accessor (plus `constexpr` Min/Max for a clamped numeric). `ConfigDefaults.h` is split by area (`Appearance`, `Gaps`, `Limits`, `Screens`, `Scrolling`, `ScrollingBehavior`, `ScrollingShortcuts`, `Shaders`, `Workspaces`).
2. `include/PhosphorEngineRuntime/ConfigKeys.h`: group and `xxxKey()` accessors, if new (`ConfigKeysScrolling.h` for a scrolling group, `ConfigKeysWorkspaces.h` for a workspaces group). NOT `ConfigDefaults.h`, which declares none of them. The call is still spelled `ConfigDefaults::` because ConfigDefaults inherits the chain.
3. `src/config/settingsschema*.cpp`: register the `{key, default, QMetaType, description, coercion}` KeyDef in its group. **The store takes its default, type and clamping from the schema, not from the getter.** Skip this and the setting silently reads back as the type-default. The description field is user-facing prose and is held to the plain-prose rules (see User-facing text).
4. `include/PhosphorEngineRuntime/ISettings.h`: signal in ISettings.
5. `include/PhosphorEngineRuntime/Settings.h`: Q_PROPERTY + getter + setter declarations (`override`). **No member variable.**
6. The matching `src/config/settings/*.cpp`: store-backed getter (`m_store->read<T>(group, key)`) and setter. There is **no** load/save/reset arm to write. Persistence goes through the store. Setters live in that directory split by concern (`setters.cpp`, `shortcuts.cpp`, `storescalars.cpp`, `scrolling.cpp`, `triggers.cpp`, `perscreen.cpp`, `disable.cpp`, `uienums.cpp`, and so on), NOT in `src/config/settings.cpp`.

A setting only PlasmaZones means anything by (KWin's, or plasmazonesd's own) is not an engine setting: it goes in `plasmazones/src/common/hostsettings.cpp` (see Settings architecture above), in this repository.

An unclamped setter compares, early-returns, writes, then emits. A **clamped** setter must write first and compare after, because the schema's coercion runs on the write and the stored value may differ from the value passed in.

### Config key strings
- ALL config group names and key strings MUST use `ConfigDefaults::` accessors, never an inline `QStringLiteral("...")`
- Group accessors: `ConfigDefaults::snappingBehaviorGroup()`, key accessors: `ConfigDefaults::enabledKey()`
- v2 groups use dot-paths mirroring the UI hierarchy (e.g. `"Snapping.Behavior.ZoneSpan"`)
- Key accessors are generic (e.g. `enabledKey()`, `triggersKey()`). The group gives the context.

### Shortcuts
- `PhosphorShortcuts::IBackend` (KGlobalAccel / XDG Portal / D-Bus fallback). Never use KGlobalAccel directly
- Register via `ShortcutManager`. Dynamic updates come through settings signals

## Skills and agents

The skills and agents come from two plugins: `plasmazones` for PlasmaZones' own, `phosphor-works` for the shared ones. Invoke them rather than reconstructing the procedure:
- `phosphor-works:build`, then `plasmazones:build` for PlasmaZones' extras: configure, build and test. Carries the two `OFF`-by-default flags that make a suite silently run nothing, the warning-vs-error grep, the ctest D-Bus isolation, and the non-unity gate.
- `plasmazones:add-setting`: the six files a setting touches, in the store-backed shape.
- `plasmazones:verify-live`: nested-KWin harness for verifying placement and effect changes against a real compositor.
- `plasmazones:algorithm-api`: extend the Luau tiling-algorithm API (ctx inputs, outputs, pluau helpers, metadata and capabilities), including the keys `LuauTileAlgorithm` silently drops.
- `plasmazones:shader-pack`: write, change or preview one shader pack, or change the uniform contract packs read.
- `phosphor-works:code-audit`: audit-then-remediate loop: read-only Phase A passes, then one Phase B fix with confirmation rounds.
- `plasmazones:shader-theme`: build a cohesive shader theme.
- `phosphor-works:record-lesson`: put what a session learned where the next session will read it.

The `plasmazones` plugin's agents: `plasmazones:kwin-compositor-reviewer` and the shader-theme art and critique agents (`plasmazones:shader-art-director`, `plasmazones:shader-material-reviewer`, `plasmazones:shader-motion-reviewer`). The shared `phosphor-works` agents cover the rest and read PlasmaZones' notes for their domain (`plasmazones:review-notes`): the `cpp-qt`, `qml`, `wayland`, `build`, `config`, `shader` and `luau` reviewers the audit dispatches, `phosphor-works:crash-triage` (core or hang to mechanism), `phosphor-works:source-scout` (what a KWin or Qt API actually does, from the installed version's source) and `phosphor-works:perf-expert`. `phosphor-works:debug` is the debugging procedure.

The `phosphor-works` plugin's PreToolUse guard (`workspace/plugins/phosphor-works/hooks/guard/`, with PlasmaZones' rules in `repos/plasmazones.py`) blocks the commands these rules forbid: `sudo`, installs outside a `/tmp` stage, `pkill`/`killall`, D-Bus calls to PlasmaZones' names (`org.phosphor_works.*`) on the user's own session bus, restarting the user's KWin, plasmashell or daemon, force pushes, pushes to `main`, broad `git add`, and edits inside build trees. Run `python3 -I test_guard.py` there after changing it.

## Other repositories

The Phosphor libraries (rendering, layer-shell, animation, config, screens, rules, ipc, ...) live in their own repository, [phosphor-works/phosphor-libs](https://github.com/phosphor-works/phosphor-libs), checked out beside this one as `../phosphor-libs`. The placement engines, their models (zones, tiles, workspaces, placement) and the engine runtime live in [phosphor-works/phosphor-engine-libs](https://github.com/phosphor-works/phosphor-engine-libs), checked out as `../phosphor-engine-libs`, which builds on phosphor-libs. PlasmaZones builds both from source, each from the one commit `cmake/PlasmaZonesDependencies.cmake` pins, added with CPM as subprojects (`plasmazones_add_phosphor_libs()`, then `plasmazones_add_phosphor_engine_libs()`), and installs its own copy of the libraries that its programs use in `lib/phosphor-works/plasmazones` (phosphor-libs' `PHOSPHOR_EMBED_APP`). Everything below about phosphor-libs applies to phosphor-engine-libs the same way: `-DCPM_phosphor-engine-libs_SOURCE=<dir>` for a local checkout, `PHOSPHOR_ENGINE_LIBS_DIR=<checkout>` for the scripts, `${phosphor-engine-libs_SOURCE_DIR}` in CMake.
- A change to a library is a phosphor-libs PR. Build PlasmaZones against your checkout of it with `-DCPM_phosphor-libs_SOURCE=../phosphor-libs` (an absolute path is safest), or against a branch with `-DPHOSPHOR_LIBS_GIT_REF=<ref>`.
- Once the library change is merged, bump the pin: the commit, URL, FILE and SHA-256 together, then the same archive in every recipe the dep-pins rule names. A bump can move the library tree's own Luau and jsoncons pins too, and the rule reports those. It also reports a recipe that still fetches an archive no pin names, which is what a bump that replaces a dependency leaves behind.
- The scripts that read library files without a build (the JSON schema gate, the dep-pins rule) find the pinned tree with `tools/pinned_phosphor_libs.py`, which unpacks the pinned archive into `.cache/phosphor-libs/`. `PHOSPHOR_LIBS_DIR=<checkout>` points them at a local tree instead.
- In CMake the library tree is `${phosphor-libs_SOURCE_DIR}` and its build tree `${phosphor-libs_BINARY_DIR}`. Its shared helper modules (`PhosphorTestIsolation`, `PhosphorTestPch`) are in `${PHOSPHOR_LIBS_CMAKE_DIR}`, which is also on `CMAKE_MODULE_PATH`.
- The shader packs (surface, animation, overlay and pointer) and the animation curves are [phosphor-works/phosphor-shader-packs](https://github.com/phosphor-works/phosphor-shader-packs), shared with the other apps that draw them and checked out as `../phosphor-shader-packs`. PlasmaZones pins one commit of it in `cmake/PlasmaZonesDependencies.cmake`, fetches it like the branding release and installs every family under `share/phosphor-works/` with its `cmake/PhosphorShaderPacks.cmake` (`phosphor_install_shader_packs()`). User packs go in the same folders under `~/.local/share/phosphor-works/`. In CMake the trees are `${PHOSPHOR_<FAMILY>_PACKS_DIR}` and `${PHOSPHOR_CURVES_DIR}`, which the tests and the `shader_validate_*` gates read, and the surface install subdir `${PHOSPHOR_SURFACE_PACKS_DATA_SUBDIR}` goes to `PhosphorSurfaceShaders::setSurfacePackDataSubdir()` at startup. A pack change is a phosphor-shader-packs PR followed by a pin bump here. `tools/pinned_shader_packs.py` finds the pinned tree for the scripts that read it without a build, and `PHOSPHOR_SHADER_PACKS_DIR=<checkout>` points them at a local checkout.
- The pack checker `phosphor-pack-validate` is phosphor-engine-libs' `tools/phosphor-pack-validate`. It builds with the pinned engine tree, and PlasmaZones installs it.
- The release recipes (Arch, Debian, RPM and OBS), the release workflow (`plasmazones-release.yml`) and the KWin rebuild watch (`plasmazones-rebuild-watch.yml`) live in [phosphor-works/packaging](https://github.com/phosphor-works/packaging), in `plasmazones/` and `.github/workflows/`, checked out as `../packaging`. A push of a `v*` tag here starts the release there through `.github/workflows/release-dispatch.yml`. The release builds this tree at the tag with the recipes of the packaging repository, and makes the GitHub release here. The Nix recipe and modules stay in `nix/` here, beside the flake. A change that touches a recipe and this tree is a change set: the same branch name in both repositories. CI here reads the packaging branch of the same name when there is one, and the packaging repository's CI reads the PlasmaZones branch of the same name.
