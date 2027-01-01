# QDebi — Implementation Roadmap & TODO

A modern Debian (`.deb`) package installer built with **C++20**, **Qt 6 Quick / QML**, **`libarchive`**, and an **APT/dpkg + `pkexec`** backend.

---

## Phase 1: Project Scaffolding & Build Setup
Establish the CMake build system, repository layout, and verify a minimal Qt 6 QML app compiles and runs.

- [x] Create `.gitignore` (ignore `build/`, `.cache/`, `compile_commands.json`, IDE files)
- [x] Create root `CMakeLists.txt` (C++20, Qt 6 `Core`, `Gui`, `Widgets`, `Qml`, `Quick`, `QuickControls2`, `Concurrent`, `Test`, `libarchive` via `PkgConfig`)
- [x] Configure `qdebi_core` static library target and `qdebi` QML executable target (`qt_add_qml_module`)
- [x] Create `tests/CMakeLists.txt` and enable CTest
- [x] Create minimal `src/main.cpp` (desktop-native style via `QApplication` + `Fusion` fallback) and placeholder `qml/Main.qml`
- [x] **Verify**: `cmake -B build -G Ninja && cmake --build build` succeeds cleanly

---

## Phase 2: Core `.deb` Archive & Control Parsing
Implement fast, in-process `.deb` inspection using `libarchive` (no `dpkg-deb` subprocess needed).

- [x] Define `src/core/PackageMetadata.h` (`DebFileEntry`, `PackageMetadata`)
- [x] Implement `src/core/ControlFileParser.h/.cpp` (RFC-822 / Deb822 parser, multi-line `Description` formatting, dependency list splitting with versions & `|` alternatives)
- [x] Implement `src/core/DebArchiveReader.h/.cpp` (`libarchive` reader for `ar` container, `debian-binary` validation, `control.tar.*` extraction, `data.tar.*` file entry listing across `gz`/`xz`/`zst`/`bz2`)
- [x] Add `tests/TestControlFileParser.cpp` (valid files, folded lines, `.` paragraph breaks, dependency constraints, malformed input)
- [x] Add `tests/TestDebArchiveReader.cpp` (programmatically generate real `.deb` archives in temp dir and test parsing + corrupt archive error handling)
- [x] **Verify**: `ctest --test-dir build --output-on-failure` passes all Phase 2 tests

---

## Phase 3: System Backend & APT/dpkg Integration
Mirror GDebi's unprivileged dependency simulation and `pkexec` privileged install/remove workflow, plus a mock backend for local testing.

- [x] Define `src/core/PackageStatus.h` (`InstallRelation`, `DependencyAction`, `DependencyItem`, `DependencyCheckResult`, `OperationResult`)
- [x] Define `src/core/IPackageBackend.h` abstract async interface
- [x] Implement `src/core/AptOutputParser.h/.cpp`:
  - [x] `parseDpkgQueryStatus` (installed state & version)
  - [x] `parseAptSimulateOutput` (`Inst` / `Remv` / unmet & broken dependency parsing)
  - [x] `parseAptStatusFdLine` (`dlstatus`, `pmstatus`, `pmerror` progress parsing)
- [x] Implement `src/core/AptCliBackend.h/.cpp`:
  - [x] Architecture compatibility check (`dpkg --print-architecture` & foreign architectures)
  - [x] Installed version comparison (`dpkg-query`, `dpkg --compare-versions`)
  - [x] Unprivileged dry run (`LC_ALL=C apt-get --simulate --no-show-upgraded -o Debug::NoLocking=true install /abs/path/file.deb`)
  - [x] Privileged install/upgrade/reinstall/downgrade via `pkexec env DEBIAN_FRONTEND=noninteractive apt-get install -y ...`
  - [x] Privileged remove via `pkexec env DEBIAN_FRONTEND=noninteractive apt-get remove -y <pkg>`
  - [x] Handle Polkit cancellation cleanly (`exitCode == 126 || 127` -> `cancelled = true`, no error)
  - [x] Buffer stdout/stderr in memory and attach `fullLog` for error-only display
- [x] Implement `src/core/MockPackageBackend.h/.cpp` supporting scenarios (`install`, `upgrade`, `reinstall`, `downgrade`, `missing-deps`, `fail`, `cancel`)
- [x] Add `tests/TestAptOutputParser.cpp`
- [x] **Verify**: `ctest --test-dir build --output-on-failure` passes all Phase 3 tests

---

## Phase 4: Qt Models & Application Controller
Bridge the C++ core/backend to QML with clean reactive properties, filtered models, and state management.

- [x] Implement `src/models/FileListModel.h/.cpp` (`QAbstractListModel` + `FileFilterModel` `QSortFilterProxyModel`)
- [x] Implement `src/models/DependencyModel.h/.cpp` (`QAbstractListModel` for dependency actions & missing items)
- [x] Implement `src/controller/PackageController.h/.cpp`:
  - [x] Async `.deb` loading via `QtConcurrent::run` (UI stays responsive)
  - [x] Full state machine (`Empty`, `Loading`, `CheckingDeps`, `Ready`, `Working`, `Error`)
  - [x] Action labels & flags (`Install`, `Upgrade`, `Reinstall`, `Downgrade`, `Remove`)
  - [x] Error-only log state (`hasError`, `errorSummary`, `errorLog`, `copyErrorLog()`, `dismissError()`)
  - [x] Ensure success and Polkit cancel keep `hasError == false` and logs hidden
- [x] Add `tests/TestPackageController.cpp` (verify loading, state transitions, success hides logs, cancel hides logs, failure reveals error log, remove flow)
- [x] **Verify**: `ctest --test-dir build --output-on-failure` passes all Phase 4 tests

---

## Phase 5: Qt 6 QML User Interface
Build the responsive, desktop-native QML UI with core GDebi tabs and error-only log display.

- [x] Wire full CLI parsing in `src/main.cpp` (`[file.deb]`, `--mock`, `--mock-scenario <name>`) and register/expose `PackageController` & models to QML
- [x] Implement `qml/Main.qml` (window layout, global `.deb` drag-and-drop `DropArea`, `FileDialog`, downgrade confirmation dialog, action footer)
- [x] Implement `qml/components/EmptyDropZone.qml` (landing view when no `.deb` is loaded)
- [x] Implement `qml/components/PackageHeader.qml` (package name, version, arch badge, short description, Open `.deb` button)
- [x] Implement `qml/components/StatusBanner.qml` (status message + "View Dependency Changes" button when applicable)
- [x] Implement `qml/components/DescriptionTab.qml` (formatted multi-paragraph description & homepage link)
- [x] Implement `qml/components/DetailsTab.qml` (structured package metadata & dependency fields)
- [x] Implement `qml/components/FilesTab.qml` (live path search filter + virtualized `ListView` of files/sizes/permissions/symlinks)
- [x] Implement `qml/components/DependencyDialog.qml` (modal breakdown of packages to install/upgrade/remove/missing)
- [x] Implement `qml/components/ProgressBarSection.qml` (clean progress bar + status phase shown only while working)
- [x] Implement `qml/components/ErrorLogPanel.qml` (hidden by default; automatically shown ONLY on error, with scrollable monospace output, Copy Log, and Dismiss buttons)
- [x] **Verify**: App compiles cleanly with zero QML warnings

---

## Phase 6: End-to-End Verification & Walkthrough
Validate the complete application across all scenarios and document results.

- [x] Run full CTest suite (`ctest --test-dir build --output-on-failure`)
- [x] Create a sample `.deb` fixture for manual/interactive verification
- [x] Smoke-test all `--mock-scenario` flows (`install`, `upgrade`, `reinstall`, `downgrade`, `missing-deps`, `fail`)
- [x] Verify desktop-native light/dark palette rendering and error-only log visibility rules
- [x] Document final results and Debian/Ubuntu testing instructions in `walkthrough.md`
