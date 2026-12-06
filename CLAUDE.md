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

PlasmaZones is the window placement app of the phosphor-works suite. It snaps, tiles and scrolls windows in KDE
Plasma on Wayland. It uses Qt 6, KDE Frameworks 6, Kirigami and C++20, and it builds on phosphor-libs and
phosphor-engine-libs (see Other repositories).

| App ID | Program |
| --- | --- |
| `org.phosphor_works.PlasmaZones` | `plasmazonesd`, the daemon |
| `org.phosphor_works.PlasmaZones.Editor` | `plasmazones-editor`, the layout editor |
| `org.phosphor_works.Facet` | `plasmazones-settings`, the settings app |

The D-Bus interfaces are under `org.phosphor_works.*`, for example `org.phosphor_works.Placement.Snap`. The user
documentation is at [phosphor-works.org/plasmazones](https://phosphor-works.org/plasmazones/), and the issues are in
[the PlasmaZones repository](https://github.com/phosphor-works/PlasmaZones/issues).

### Placement modes

Each screen runs one of three placement modes. The mode applies to one screen, desktop and activity.

| Mode | What the user does | Engine in phosphor-engine-libs | Bundled data in phosphor-engine-libs |
| --- | --- | --- | --- |
| Snapping | Drags a window with a modifier held and drops it into a zone that the user drew | `libs/phosphor-snap-engine` | Layouts in `data/layouts`. User copies are in `~/.local/share/phosphor-works/layouts/`. |
| Tiling | Nothing. A Luau algorithm places the windows, through `phosphor-tiles` and `phosphor-scripting` | `libs/phosphor-tile-engine` | Algorithms in `data/algorithms/*.luau` |
| Scrolling | Nothing. The windows form columns on an endless strip, as in niri | `libs/phosphor-scroll-engine` | Templates in `data/scrolling-templates` |

- phosphor-engine-libs installs the bundled layouts, algorithms and templates when PlasmaZones adds it. To change
  one, open a phosphor-engine-libs pull request, then move the pin here.
- The tests read the bundled data through `P_ENGINE_DATA_DIR`. The schema gate and the `engine-data-prose` rule read
  it from the pinned tree, or from `PHOSPHOR_ENGINE_LIBS_DIR=<checkout>`. The `luau-analyze` job of CI checks the
  pinned algorithms.
- The shared placement policy is in `libs/phosphor-engine` of phosphor-engine-libs. A decision of one mode never
  controls another mode. Each engine keeps its own float state
  (`libs/phosphor-engine/include/PhosphorEngine/WindowPlacement.h` there). A feature that crosses the modes is
  finished only when each mode that needs it has its part.

## Layout

Each program has a folder of its own, as Afterglow has `afterglow/` and `mux/`. A folder is named after its program
without the `plasmazones-` prefix, as `mux/` holds `aglow-mux`. The main program keeps the name of the app, as
`afterglow/` does. Code that more than one program links is a library in `libs/`.

| Folder | Program or library | Contents |
| --- | --- | --- |
| `plasmazones/` | `plasmazonesd`, the daemon and KWin host of the engine runtime | `src/` (with `dbus/`, the adaptors of the daemon-only `plasmazones_dbus` library), `data/` (the systemd unit, the D-Bus activation file, the daemon desktop entries, the D-Bus interface XML in `dbus/`, and the data that the whole app shares: the translation catalogs in `translations/`, the What's New list and its schema, the placement host descriptor), and `tests/`, the tests of the daemon and the tests that cross programs |
| `editor/` | `plasmazones-editor`, the layout editor | `src/`, `qml/`, `data/` (desktop entry and AppStream metadata), `tests/` |
| `settings/` | `plasmazones-settings`, the settings app | `src/` (with `shaderpreview/`, the `plasmazones_shaderpreview` library that only it links), `qml/`, `data/` (desktop entry and AppStream metadata), `tests/` (which link only `libs/` and the test support). It is self-contained, so that it can move to the Facet repository |
| `kwin-effect/` | `kwin_effect_plasmazones`, the KWin effect | Overlays, decorations, tab indicators and transitions |
| `kcm/` | `kcm_plasmazones_about`, the System Settings module | `about/` (its QML stays in `ui/`, where `kcmutils_add_qml_kcm` reads it) and `data/` (the System Settings category) |
| `libs/plasmazones-core/` | `plasmazones_core` | `src/` with `core/`, `common/` and `config/`: the code that the daemon, the editor, the settings app, the tools and the tests link, and `tests/` |
| `libs/plasmazones-test-support/` | `plasmazones_test_support`, `pz_test_app_directory_name` | The fixtures in `helpers/` that several tests folders use, and `cmake/PlasmaZonesTestSupport.cmake`: the setup of each tests folder and the check that every test runs with the isolation |
| `libs/plasmazones-mesh-sim/` | `plasmazones_mesh_sim` | The wobble-lattice integrator that the KWin effect and the animation preview of the settings app both run |
| `tools/` | The developer tools that build with `PLASMAZONES_BUILD_TOOLS` (`shader-render`, `settings-schema-dump`), the repository checks (`check-conventions.py`, `validate-json-schemas.py`), the nested KWin harness (`nested-kwin/`), and `plasmazones-report.sh`, which installs as `plasmazones-report` |
| `cmake/` | `PlasmaZonesDependencies.cmake` (the pins), and the CPack, translation, uninstall and service cache modules |
| `nix/` | The Nix recipe and modules that `flake.nix` imports |
| `docs/` | The user documents, the build page, the D-Bus reference and the architecture decisions |
| `LICENSES/` | The license texts. `REUSE.toml` licenses the files that cannot hold a header |
| `.copr/` | The SRPM recipe that the COPR webhook runs. It stays here because COPR clones this repository at each tag |

The app icons, the shader packs and the animation curves are not in this tree. The icons install from the pinned
branding release. The packs and curves install from the pinned phosphor-shader-packs commit. The pack checker
`phosphor-pack-validate` builds from the pinned phosphor-engine-libs tree.

### Targets and build options

- `qt_add_qml_module` lists every QML file of a module. A QML file that is not listed gives a "not a type" error at
  run time. Each file of `editor/qml/` and `settings/qml/` keeps the resource path that it had in the old
  `plasmazones/src/`. The glob beside each
  `qt_add_qml_module` gives it a `QT_RESOURCE_ALIAS`.
- `PLASMAZONES_USE_KDE_FRAMEWORKS=OFF` is the portable build. It has no KWin effect, no KCM and no dynamic
  workspaces, which compile out under the define of the same name. It still needs KF6 `Kirigami` for the settings
  app.
- With `PLASMAZONES_USE_KDE_FRAMEWORKS=ON`, the build also needs `KCMUtils`, `GlobalAccel`, `ColorScheme` (for the
  KWin effect) and `Config` (for kwinrc in dynamic workspaces). `Activities` is optional in both builds. Only
  `phosphor-workspaces` of phosphor-engine-libs looks it up.
- The backends that a build can replace are `PhosphorConfig::IBackend`, `PhosphorShortcuts::IBackend` and
  `IWallpaperProvider`.

| Option | Default | Effect |
| --- | --- | --- |
| `PLASMAZONES_USE_KDE_FRAMEWORKS` | `ON` | Builds the KDE integration: the KWin effect, the KCM and dynamic workspaces |
| `PLASMAZONES_BUILD_KWIN_EFFECT` | `ON` | Builds the KWin effect, which needs KWin 6.7 or later. Only with `PLASMAZONES_USE_KDE_FRAMEWORKS` |
| `PLASMAZONES_BUILD_TOOLS` | `OFF` | Builds the developer tools in `tools/`. Every preset turns it on |
| `PLASMAZONES_INSTALL_SHADER_RENDER_TOOL` | `OFF` | Installs `plasmazones-shader-render`. Only with `PLASMAZONES_BUILD_TOOLS` |
| `PLASMAZONES_INSTALL_SHADER_PACKS` | `ON` | Installs the shader packs and curves. A distribution that packages phosphor-shader-packs turns it off |
| `PLASMAZONES_UNITY_BUILD` | `ON` | In a superbuild, builds this tree and the libraries that it adds as unity. As the top-level project, the switch is `CMAKE_UNITY_BUILD` |
| `PLASMAZONES_ENABLE_LTO` | `ON` | Uses link-time optimization in a `Release` build |
| `ENABLE_PCH` | `ON` | Uses precompiled headers. The libraries read the same option |

## Build and test

```bash
cmake --workflow --preset dev                                             # configure into build/, build, test
ctest --test-dir build --output-on-failure --no-tests=error -R <name>    # one test
```

- Follow `phosphor-works:build`, then `plasmazones:build`, for the memory cap, the jobs, the warning check and the
  non-unity gate. [docs/BUILD.md](docs/BUILD.md) has the install, the uninstall, the run from the build tree, the
  formatters and the translations.
- The presets turn on `BUILD_TESTING` and `PLASMAZONES_BUILD_TOOLS`. Configure a build directory without a preset and
  without `-DBUILD_TESTING=ON`, and it has no tests. Plain `ctest` then reports success.
- CI calls the shared C++ CI of the workspace repository with the `dev` preset. It also builds with
  `PLASMAZONES_USE_KDE_FRAMEWORKS=OFF`.
- The `shader_validate_animations`, `shader_validate_surface` and `shader_validate_pointer` tests need
  `glslangValidator` or `glslang`. They fail when neither is on `PATH`. On x86-64 Linux, the configure fetches the
  pinned glslang release and puts it on the `PATH` of these tests. On other systems, install the glslang package.
- ECM registers the `appstreamtest` test only when `appstreamcli` (the `appstream` package) is present at configure
  time. Without it, `ctest -R ^appstreamtest$ --no-tests=error` fails. Install it, then configure again.
- `cmake/PlasmaZonesDependencies.cmake` pins phosphor-libs, phosphor-engine-libs, phosphor-components, the branding
  release, the shader packs and glslang, each with a version, a URL, a file name and a SHA-256. The first configure
  downloads them with CPM into `.cache/cpm`. For a build with no network, see [docs/BUILD.md](docs/BUILD.md).
- The install rules declare no `COMPONENT`. `DESTDIR=/tmp/stage cmake --install build` stages the whole tree without
  root.

### Conventions checker

`tools/check-conventions.py` checks the rules of this file that a script can decide. It runs on pre-commit for the
staged files and in CI for the whole tree.

```bash
python3 tools/check-conventions.py              # the whole tree
python3 tools/check-conventions.py --list-rules
python3 tools/check-conventions.py --selftest
```

| Rule area | What it checks |
| --- | --- |
| Licenses | The SPDX headers and the license split |
| C++ | `PhosphorI18n::tr()` in place of `i18n()`, and `ConfigDefaults::` accessors in place of inline config paths |
| QML | `.pragma library` in the first 128 bytes of a `.js` library |
| Text | The writing rules on the user-facing text that it can reach |
| Packaging | The DEP-5 file of the recipes (`dep5`), the archive pins of each recipe (`dep-pins`, in `tools/conventions_dep_pins.py`) and the text of the recipes (`recipe-prose`) |
| Shader packs | The same description of a chain-resolved shader parameter on each pack (`tools/conventions_shared_text.py`) |

- The `dep5`, `dep-pins` and `recipe-prose` rules read the recipes in `plasmazones/` of the packaging repository.
  They read it from `PLASMAZONES_PACKAGING_DIR`, else from `../packaging`. A whole-tree run without either reports a
  finding. The pre-commit run skips these rules. CI checks out the packaging branch of the same name, when there is
  one.
- The prose rule reaches the data JSON, `tr()` and `i18n()`, the settings schema descriptions, `.desktop` files,
  AppStream, the Nix recipe, the workflows, the recipes, the algorithm `.luau` files and the body of each
  `CHANGELOG.md` entry. Review covers the rest. It checks the bold title of an entry, a colon for effect and
  rule-of-three lists. It also checks "not just X, but Y" and a semicolon between two clauses in the past tense.
- A path that a rule cannot read as text gets one `[unreadable]` finding with the errno. `--rules` cannot turn this
  check off.

### Tests

- Write Qt Test cases: `QTEST_MAIN`, `QCOMPARE` and `QVERIFY`.
- Test the behavior, not the implementation. Mock D-Bus in the daemon tests.
- Cover the edge cases: no zones, zones that overlap, and coordinates that are not valid.

## Rules

### Licenses

- The programs, `libs/` and `tools/` are `GPL-3.0-or-later`. PlasmaZones' `libs/` are internal to the app, not
  reusable libraries, and keep the license of the code that they hold. `cmake/PlasmaZonesDependencies.cmake` is
  `LGPL-2.1-or-later`. The configuration files and the AppStream metadata are `CC0-1.0`.
- JSON has no comment syntax. Do not add a header to a `.json` file, because the header makes the file invalid. Add
  each file that cannot hold a header to `REUSE.toml`. `reuse lint` passes, and each SPDX string that is data in
  code or tests is between `REUSE-IgnoreStart` and `REUSE-IgnoreEnd`.
- `debian/copyright` in the packaging repository declares the license and the holder of each file. The `dep5` rule
  reports a file whose header and declaration are different.
- No shader pack is in this tree. phosphor-shader-packs licenses each pack with REUSE.

### User-facing text

The writing rules of the conventions apply to each text that a user reads. `check-conventions.py` reaches these:

- The `description` and `name` fields in `plasmazones/data/**/*.json` and in `whatsnew.json`.
- The pack and curve metadata of phosphor-shader-packs (`pack-data-prose`), and the bundled layouts, scrolling
  templates and algorithm descriptions of phosphor-engine-libs (`engine-data-prose`).
- The `CHANGELOG.md` entries, the `Name`, `GenericName` and `Comment` of the `.desktop` files, and the AppStream
  summaries and descriptions.
- The package descriptions of the recipes in the packaging repository (`recipe-prose`) and the Nix `meta` in `nix/`.
- Each translatable string: `PhosphorI18n::tr()` in C++, and `i18n()` and `i18nc()` in QML.

Review covers the rest. The branding repository checks the `<desc>` text of the app icons itself. A typographic
separator between two names is correct, for example the `%1 — %2` display format of a layout and a zone. A settings
path is correct too, for example `Settings → Snapping`.

### Settings that change

- A setting that you rename or restructure inside one schema version takes the new key. The old value is lost, and
  the user gets the default. This is correct.
- Do not add migration code for a renamed key or a deprecated setting inside one schema version.
- Do not write an empty string to clear an obsolete key on save.
- Do not read a fallback or legacy group when the primary group is empty.
- Such code must be tested for as long as it exists, and it is never removed.

### Schema version migrations

A change of `ConfigSchemaVersion` is the one exception.

- The migration chain is PlasmaZones' own, in `libs/plasmazones-core/src/config/`. The engine runtime only declares
  the keys. `initPlasmaZonesHost()` gives it `ConfigSchemaVersion` and `ConfigMigration::ensureJsonConfig` through
  `setConfigMigrationHost()`.
- Each version gets one migration function in its own `configmigration_v<N>.cpp`, named for the version that it
  makes, and one `MigrationStep` entry. The registry and `ensureJsonConfig()` are in `configmigration.cpp`.
- A migration function changes the whole JSON root in place and writes the new `_version`.
- The frozen group and key names of the older versions are in `legacyconfigkeys.h`, only for the migration code.
- A scratch key that a step leaves at the config root starts with an underscore, so that a save of the engine runtime
  keeps it.
- `test_configmigration_golden` migrates a real config of each version and compares the result with the recorded
  output. A change to the chain does not change that output.
- `ensureJsonConfig()` runs the migration chain at startup.
- A fallback read of one key outside a migration function is ad-hoc migration. Do not add one.

### Security

- Validate user input where it enters the system.
- Clean each file path, so that it cannot leave its directory.

### D-Bus

- The daemon adaptors are `QDBusAbstractAdaptor` subclasses that are written by hand in `plasmazones/src/dbus`. Keep
  them the same as `plasmazones/data/dbus/*.xml`, which installs. Only the shell service libraries generate their
  adaptors with `qt6_add_dbus_adaptor()`.
- Use `QDBusConnection::sessionBus()`. Keep the methods simple. Use `QVariantMap` for complex data.

## Code

### Names

| Item | Form |
| --- | --- |
| Fields of a plain struct | `camelCase`, with no prefix |
| Constants | `PascalCase` in a class, `UPPER_SNAKE` at global scope |
| Signals | The past tense, for example `layoutChanged` |
| Slots | A verb, for example `saveLayout` |
| QML files and components | `PascalCase.qml` |
| QML ids, properties and functions | `camelCase` |

### C++

- PlasmaZones' code is in `namespace PlasmaZones`. The engine runtime is `namespace PhosphorEngineRuntime`, in
  `libs/phosphor-engine-runtime` of phosphor-engine-libs, included as `<PhosphorEngineRuntime/X.h>`. It holds the
  settings model, the core, the tracker and drag resolver, the services, the overlays and controllers, and the
  `EngineRuntime` hub that plasmazonesd hosts.
- `core/` and `config/` hold only PlasmaZones' own code: `supportreport`, `translationloader`,
  `singleinstanceservice`, `modifierutils`, `dbusvariantutils`, `settingsvaluelabels`, the config migration and
  `version.h`.
- PlasmaZones' code sees the runtime without a qualifier through `common/engineruntimenamespace.h`. Forward-declare
  a runtime type in `namespace PhosphorEngineRuntime`. In `PlasmaZones`, the same declaration makes a different,
  incomplete type.
- A program includes its own headers relative to its `src/` folder, for example `"pages/x.h"` in the settings app
  and `"host/x.h"` in the daemon. The headers of `plasmazones_core` are `"core/..."`, `"common/..."` and
  `"config/..."`. The relative paths of the programs do not collide, so the tests can see all of them.
- Use `Q_OBJECT`, and `Q_PROPERTY` with `READ`, `WRITE` and `NOTIFY`.
- Forward-declare in headers. Order the includes: own header, project, KDE, Qt.
- Put `PLASMAZONES_EXPORT` on the public API classes of `libs/plasmazones-core`. `plasmazones_shaderpreview` and
  `plasmazones_dbus` have their own export macros. A phosphor library uses its own `PHOSPHOR<LIB>_EXPORT`. In a
  library header, `PLASMAZONES_EXPORT` is a macro that is not defined.
- Do not copy a QObject.
- Use `QStringLiteral()` for each string constant, MIME types included. The root `CMakeLists.txt` defines
  `QT_NO_CAST_FROM_ASCII`, so a plain `"string"` for a `QString` or a `QJsonObject` does not compile.
- `QUuid::toString()` keeps the braces, except in a file path, which uses `WithoutBraces`.

### QML

- Use Kirigami, QtQuick.Controls and QtQuick.Layouts.
- Take colors from `Kirigami.Theme` and spacing from `Kirigami.Units`. Do not write the values in the code.
- Refer to a zone by its id (a QUuid), never by its index.
- Give each interactive element an `Accessible.name`.
- A `PascalCase.js` library declares `.pragma library` in its first 128 bytes. `qt_add_qml_module` reads only that
  far. Past it, Qt warns that each document that imports the file evaluates it again. The `js-pragma` rule checks
  this.

### Architecture

- The services get their dependencies through the constructor. The editor's `ILayoutService`, `ZoneManager` and
  `SnappingService` show the shape.
- Placement runs in the engine runtime of phosphor-engine-libs (`EngineRuntime`), behind the three engines, and the
  daemon hosts it. The KWin effect draws the overlays, the decorations and the tab indicators.
- The logic is in C++ and the UI in QML. Controllers connect them through `Q_PROPERTY`.
- Layouts are JSON in `~/.local/share/phosphor-works/layouts/`, with geometry relative to the screen (0.0 to 1.0).
- PlasmaZones runs on Wayland only. A custom layer-shell QPA plugin shows the overlays. XWayland windows are
  handled in the Wayland session.

### Translations

- C++ uses `PhosphorI18n::tr()`. Do not use `KLocalizedString`, `i18n()` or `i18nc()` in C++.
- QML uses `i18n()` and `i18nc()`, through `PhosphorLocalizedContext`.
- `cmake --build build --target update-ts` extracts the strings into `plasmazones/data/translations/`.

### Settings

- `ISettings` is the interface. `Settings` implements it with a `PhosphorConfig::Store` over a
  `PhosphorConfig::IBackend`. The default backend is `JsonBackend`, in
  `~/.config/phosphor-works/plasmazones/config.json`.
- `ConfigDefaults` holds each default value.
- These choices of PlasmaZones about KWin and its own process are not engine settings:
  - the consent to per-output desktops
  - the takeover of the stock shortcuts
  - the graphics API and GPU of the Rendering group
  - the Focused animation mode of the KWin effect, in the engine's Animations group

  `libs/plasmazones-core/src/common/hostsettings.{h,cpp}` declares them through the host settings extension
  (`HostSettingsExtension`), which `initPlasmaZonesHost()` installs at the start of each `main`. `HostSettings`
  serves them. `HostSettings::registerWith` adds the ones that the D-Bus settings registry serves, through
  `SettingsService::registerHostSetting`, and the daemon calls it on each `init()`. A new setting for KWin or for
  plasmazonesd only goes there.
- The editor keeps its own settings in `EditorController`, because it is a separate process.

### Add a setting

Use the `plasmazones:add-setting` skill, which has a full example. An engine setting is in the engine runtime of
phosphor-engine-libs, so you add it with a phosphor-engine-libs pull request and then move the pin here. These are
the steps, with paths in that library:

1. In `include/PhosphorEngineRuntime/ConfigDefaults<Area>.h`, add the default accessor. Add `constexpr` minimum and
   maximum values for a clamped number. The areas are `Appearance`, `Gaps`, `Limits`, `Screens`, `Scrolling`,
   `ScrollingBehavior`, `ScrollingShortcuts`, `Shaders` and `Workspaces`.
2. In `include/PhosphorEngineRuntime/ConfigKeys.h`, add a new group and its `xxxKey()` accessors.
   `ConfigKeysScrolling.h` holds the scrolling groups, and `ConfigKeysWorkspaces.h` the workspaces groups.
   `ConfigDefaults.h` declares no keys, but the call is `ConfigDefaults::`, because ConfigDefaults inherits the keys.
3. In `src/config/settingsschema*.cpp`, register the `{key, default, QMetaType, description, coercion}` KeyDef in its
   group. The store takes the default, the type and the clamp from the schema, not from the getter. Without this
   step, the setting always reads back as the default of its type. The description is user-facing text.
4. In `include/PhosphorEngineRuntime/ISettings.h`, add the signal.
5. In `include/PhosphorEngineRuntime/Settings.h`, add the `Q_PROPERTY` and the getter and setter declarations with
   `override`. Add no member variable.
6. In the matching file of `src/config/settings/`, write the getter (`m_store->read<T>(group, key)`) and the setter.
   The store saves the value, so there is no load, save or reset code. The setters are split by subject
   (`setters.cpp`, `shortcuts.cpp`, `storescalars.cpp`, `scrolling.cpp`, `triggers.cpp`, `perscreen.cpp`,
   `disable.cpp`, `uienums.cpp` and others), not in `src/config/settings.cpp`.

A setter without a clamp compares the values, returns when they are equal, writes, then emits. A clamped setter
writes first and compares after. The coercion of the schema runs on the write, so the stored value can be different
from the value that the caller gave.

### Config keys

- Each config group name and key string comes from a `ConfigDefaults::` accessor, never from an inline
  `QStringLiteral("...")`.
- Group accessors look like `ConfigDefaults::snappingBehaviorGroup()`, and key accessors like
  `ConfigDefaults::enabledKey()`. A key accessor is generic, and the group gives it its context.
- Version 2 groups are dot paths that follow the UI, for example `"Snapping.Behavior.ZoneSpan"`.

### Shortcuts

- Use `PhosphorShortcuts::IBackend` (KGlobalAccel, the XDG portal or the D-Bus fallback). Do not use KGlobalAccel
  directly.
- Register shortcuts through `ShortcutManager`. Changes come through the settings signals.

## Skills and agents

PlasmaZones' own skills and agents come from the `plasmazones` plugin. The shared ones come from `phosphor-works`.
Use a skill in place of writing its procedure again.

| Skill | Use |
| --- | --- |
| `phosphor-works:build`, then `plasmazones:build` | Configure, build and test. It has the two options that are off by default and make a suite run nothing, the warning check, the D-Bus isolation of ctest and the non-unity gate. |
| `plasmazones:add-setting` | The six files that a setting changes. |
| `plasmazones:verify-live` | The nested KWin harness, to check a placement or effect change in a real compositor. |
| `plasmazones:algorithm-api` | The Luau API of the tiling algorithms: inputs, outputs, `pluau` helpers, metadata, capabilities, and the keys that `LuauTileAlgorithm` drops without a message. |
| `plasmazones:shader-pack` | Write, change or preview one shader pack, or change the uniform contract of the packs. |
| `plasmazones:shader-theme` | Make a shader theme whose packs fit together. |
| `phosphor-works:code-audit` | The audit loop: read-only passes, then one fix pass with rounds of confirmation. |
| `phosphor-works:debug` | Find the cause of a crash or a hang. |
| `phosphor-works:record-lesson` | Write down what a session learned, where the next session reads it. |

- The `plasmazones` plugin has `plasmazones:kwin-compositor-reviewer` and the shader theme agents
  (`plasmazones:shader-art-director`, `plasmazones:shader-material-reviewer` and
  `plasmazones:shader-motion-reviewer`).
- The shared reviewers (`cpp-qt`, `qml`, `wayland`, `build`, `config`, `shader` and `luau`) read PlasmaZones' notes
  for their domain (`plasmazones:review-notes`). `phosphor-works:crash-triage` takes a core or a hang to its cause.
  `phosphor-works:source-scout` reads what a KWin or Qt API does in the source of the installed version.
  `phosphor-works:perf-expert` measures performance.
- The guard of the `phosphor-works` plugin (`workspace/plugins/phosphor-works/hooks/guard/`, with PlasmaZones' rules
  in `repos/plasmazones.py`) stops the commands that these rules forbid. Examples are `sudo`, an install outside a
  `/tmp` stage, `pkill`, a D-Bus call to `org.phosphor_works.*` on the user's session bus, and a restart of the user's
  KWin, plasmashell or daemon. Run `python3 -I test_guard.py` there after a change to it.

## Other repositories

- The Phosphor libraries (rendering, layer-shell, animation, config, screens, rules, IPC and others) are in
  [phosphor-works/phosphor-libs](https://github.com/phosphor-works/phosphor-libs), checked out as `../phosphor-libs`.
- The placement engines, their models (zones, tiles, workspaces, placement) and the engine runtime are in
  [phosphor-works/phosphor-engine-libs](https://github.com/phosphor-works/phosphor-engine-libs), checked out as
  `../phosphor-engine-libs`. It builds on phosphor-libs.
- PlasmaZones builds both from the commits that `cmake/PlasmaZonesDependencies.cmake` pins. CPM adds them as
  subprojects (`plasmazones_add_phosphor_libs()`, then `plasmazones_add_phosphor_engine_libs()`). PlasmaZones
  installs its own copy of the libraries that its programs use in `lib/phosphor-works/plasmazones`
  (`PHOSPHOR_EMBED_APP` of phosphor-libs).
- The Nix package builds the pinned phosphor-libs as a derivation of its own (`nix/phosphor-libs.nix`) and links it
  with `-DPHOSPHOR_LIBS_INSTALLED=ON`: no private copy of those libraries, and the layer-shell plugin comes from Qt's
  plugin path. phosphor-engine-libs and phosphor-components are still built in the tree. Every other build embeds
  phosphor-libs. `PLASMAZONES_PHOSPHOR_PACKAGES` in `cmake/PlasmaZonesDependencies.cmake` lists the packages that
  the Nix build finds, so a new phosphor-libs library that PlasmaZones links goes there too.

The items below name phosphor-libs. They apply to phosphor-engine-libs in the same way:
`-DCPM_phosphor-engine-libs_SOURCE=<dir>`, `PHOSPHOR_ENGINE_LIBS_DIR=<checkout>` and
`${phosphor-engine-libs_SOURCE_DIR}`.

- A change to a library is a phosphor-libs pull request. To build PlasmaZones against your checkout, pass
  `-DCPM_phosphor-libs_SOURCE=<absolute path>`. To build against a branch, pass `-DPHOSPHOR_LIBS_GIT_REF=<ref>`.
- After the library change merges, move the pin: the commit, URL, file name and SHA-256 together. Then change the
  same archive in each recipe that the `dep-pins` rule names. The rule also reports the Luau and jsoncons pins of the
  library tree when they move. It reports a recipe that fetches an archive that no pin names, too.
- The scripts that read library files without a build (the JSON schema gate, the `dep-pins` rule) find the pinned
  tree with `tools/pinned_phosphor_libs.py`. It unpacks the pinned archive into `.cache/phosphor-libs/`.
  `PHOSPHOR_LIBS_DIR=<checkout>` points them at a local tree.
- In CMake, the library tree is `${phosphor-libs_SOURCE_DIR}` and its build tree is `${phosphor-libs_BINARY_DIR}`.
  The shared helper modules (`PhosphorTestIsolation`, `PhosphorTestPch`) are in `${PHOSPHOR_LIBS_CMAKE_DIR}`, which
  is also on `CMAKE_MODULE_PATH`.
- The shader packs (surface, animation, overlay and pointer) and the animation curves are in
  [phosphor-works/phosphor-shader-packs](https://github.com/phosphor-works/phosphor-shader-packs), checked out as
  `../phosphor-shader-packs`. PlasmaZones pins one commit, fetches it like the branding release, and installs each
  family under `share/phosphor-works/` with `phosphor_install_shader_packs()`. User packs go in the same folders
  under `~/.local/share/phosphor-works/`.
- In CMake, the pack trees are `${PHOSPHOR_<FAMILY>_PACKS_DIR}` and `${PHOSPHOR_CURVES_DIR}`. The tests and the
  `shader_validate_*` tests read them. Each program gives `${PHOSPHOR_SURFACE_PACKS_DATA_SUBDIR}` to
  `PhosphorSurfaceShaders::setSurfacePackDataSubdir()` at startup.
- A pack change is a phosphor-shader-packs pull request, then a pin move here. `tools/pinned_shader_packs.py` finds
  the pinned tree for the scripts, and `PHOSPHOR_SHADER_PACKS_DIR=<checkout>` points them at a local checkout.
- The pack checker `phosphor-pack-validate` is `tools/phosphor-pack-validate` of phosphor-engine-libs. It builds with
  the pinned tree, and PlasmaZones installs it.
- The release recipes (Arch, Debian, RPM and OBS), the release workflow (`plasmazones-release.yml`) and the KWin
  rebuild watch (`plasmazones-rebuild-watch.yml`) are in
  [phosphor-works/packaging](https://github.com/phosphor-works/packaging), in `plasmazones/` and
  `.github/workflows/`, checked out as `../packaging`.
- A push of a `v*` tag here starts the release there, through `.github/workflows/release-dispatch.yml`. The release
  builds this tree at the tag with the recipes of the packaging repository, and makes the GitHub release here. The
  COPR webhook clones this repository at the tag and runs `.copr/Makefile`, which takes the spec from the packaging
  repository.
- The Nix recipe and modules stay in `nix/`, beside the flake.
- A change to a recipe and to this tree is a change set: the same branch name in both repositories. CI here reads the
  packaging branch of the same name when there is one. The CI of the packaging repository reads the PlasmaZones
  branch of the same name.
