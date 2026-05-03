# SavvyCAN Modifications - Session Summary (March 2026)

## What Was Done

### 1. Holley Matching Criteria (DBC File Manager)
Added a new DBC matching mode for Holley EFI CAN messages that masks out the source serial number (bits 10:0) using mask `0xFFFFF800`, matching only on channel/command bits 28:11.

**Files modified:**
- `dbc/dbchandler.h` — Added `HOLLEY` to `MatchingCriteria_t` enum (after GMLAN)
- `dbc/dbchandler.cpp` — Added HOLLEY else-if block in `findMsgByID()` (~line 140):
  ```cpp
  else if (matchingCriteria == HOLLEY)
  {
      if ((messages[i].ID & 0xFFFFF800) == (id & 0xFFFFF800))
          bestMatch = &messages[i];
  }
  ```
- `dbc/dbcloadsavewindow.cpp` — Added "Holley" as 4th item (index 3) in matching criteria combobox

### 2. Qt 6 Compatibility Fixes (Windows Qt 6.10.2, Pi Qt 6.8.2)
- `connections/lawicel_serial.cpp` — Removed deprecated `QSerialPort::ParityError/FramingError/BreakConditionError` cases; changed `mBuildLine.append(c)` to `mBuildLine.append(QChar(c))`
- `canframemodel.cpp:260` — Added `static_cast<int>()` for `std::min` type mismatch (qsizetype vs int)
- `re/graphingwindow.cpp:785` — Added `static_cast<int>()` for `std::max` type mismatch

### 3. Dark/Grey Theme Support
Added System/Dark/Grey theme selector in Preferences dialog using QPalette + Fusion style. Requires app restart to take effect.

**Files modified:**
- `main.cpp` — Reads `Main/Theme` setting before creating MainWindow; applies QPalette with Fusion style for Dark (theme=1) or Grey (theme=2)
- `mainsettingsdialog.cpp` — Added comboTheme population (System/Dark/Grey), connect signal, and `settings.setValue("Main/Theme", ...)` in `updateSettings()`
- `ui/mainsettingsdialog.ui` — Added "Appearance" group box with Theme combobox at top of right column

**Why QPalette instead of QSS stylesheets:** `canframemodel.cpp` reads `QPalette::Base`/`AlternateBase` directly for `BackgroundRole`/`ForegroundRole`, so stylesheets don't affect the main data table. QPalette approach themes everything correctly.

### 4. PeakCAN Plugin Fix (Windows Distribution)
**Problem:** QT SerialBus found the `peakcan` plugin name but `availableDevices()` returned empty with "No factory for plugin: 'peakcan'" error.

**Root cause:** The distribution folder's `canbus/` subfolder contained old Qt CI-build debug DLLs (e.g., `qtpeakcanbusd.dll` from Jan 2025) with incompatible metadata that poisoned Qt's plugin factory cache.

**Fix:**
- Removed the `canbus/` folder from the distribution entirely
- Added `qt.conf` in the distribution folder with `Prefix = C:/Qt/6.10.2/mingw_64` so plugins load from the Qt install directory
- This means the Windows distribution depends on Qt 6.10.2 being installed at `C:\Qt\6.10.2\mingw_64`

## Git Commits
1. `ea38b6f` — Add Holley matching criteria and fix Qt 6.10.2 compat issues
2. `8e4d2a8` — Add Dark and Grey theme options to Preferences dialog

## Build Environment

### Windows
- Qt 6.10.2 MinGW — installed at `C:\Qt\6.10.2\mingw_64`
- MinGW toolchain: `C:\Qt\Tools\mingw1310_64`
- Build: `export PATH="/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.10.2/mingw_64/bin:$PATH" && qmake && mingw32-make.exe -j4`
- Distribution: `C:\Users\Owner\Downloads\SavvyCAN-Windows_x64_CIBuild(2)\SavvyCAN-Windows_x64\`
- Note: NXP MCUXpresso has a `make.exe` on PATH that grabs the wrong `g++` — always use `mingw32-make.exe` explicitly

### Raspberry Pi 4
- Debian 13.3, Qt 6.8.2 (system packages)
- SSH: `ken@192.168.1.3` with ed25519 key at `~/.ssh/id_ed25519`
- Build: `cd ~/SavvyCAN && make clean && qmake6 && make -j4`
- Desktop shortcut: `~/Desktop/SavvyCAN.desktop` (absolute paths to Exec/Icon, Path=/home/ken/SavvyCAN)
- PCManFM `quick_exec=1` set in `~/.config/libfm/libfm.conf` for desktop shortcut execution
- Remote launch: `ssh ken@192.168.1.3 "export DISPLAY=:0 && cd ~/SavvyCAN && ./SavvyCAN &"`

## Future Ideas
- More theme options / customization
- Additional matching criteria modes
- Dynamic bus count in settings (currently hardcoded to 2)

---

# SavvyCAN Modifications - Session 2 (May 2026)

## What Was Done

### 1. CSV "Use Original Timing" playback fix
Captures with negative microsecond timestamps (monotonic since-boot timers that haven't yet wrapped past zero) caused playback to race through every frame in one tick when "Use Original Timing" was checked. Reinterpreting as `quint64` made values huge and *decreasing* over time, breaking the playback while-loop's comparison.

**Files modified:**
- `framefileio.cpp` `loadNativeCSVFile()` — after the load loop, if first frame's signed timestamp is negative, rebase all timestamps so the first frame is at 0 (preserves deltas).

### 2. Send Packets crashes — three independent bugs
**Bug A (DATA column access violation, exception 0xc0000005):** `for (i=0..7) tempData->payload().data()[i] = 0;` — `QCanBusFrame::payload()` returns by value (a temporary). On a default-constructed empty payload, `.data()` points at a 1-byte static null sentinel; writing 8 bytes through it is an access violation. The `setPayload(arr)` immediately below replaced the buffer anyway, so the loop was both broken and pointless. **Removed.**

**Bug B (trigger mutation race):** GUI thread did `tempData->triggers.clear()/append()` while the FrameSenderObject worker thread iterated those triggers. Reproducible crash typing in Interval. Fixed by exposing `FrameSenderObject::getMutex()` and wrapping the GUI mutation in a `QMutexLocker`.

**Bug C (periodic Count cellChanged storm):** `tickGUIUpdate()` called `setText` on the Count column for every active row every ~100ms. `setText` fires `cellChanged` → `onSenderCellChanged` → `processSenderCellChange` → mutex lock/unlock — flooding events that interfered with the user's active edit on neighbor cells. Fixed by `blockSignals(true)`, setting `inhibitSenderChanged`, and only calling `setText` when the value actually changed.

**Files modified:** `mainwindow.cpp`, `framesenderobject.h`

### 3. Continuous Logging button on main window
Added a checkable `btnContLog` button under "Suspend Capturing" in the right panel. Click to start logging immediately to `<last-save-dir>/SavvyCAN_log_YYYY-MM-DD_HH-mm-ss.csv`. Click again to stop. Status label shows the active filename.

**Files modified:** `ui/mainwindow.ui`, `mainwindow.cpp`, `mainwindow.h`, `framefileio.cpp`, `framefileio.h` (added `openContinuousNativeWithName(const QString&)`)

### 4. Main window layout adjustments (tablet/vertical mode)
- Outer horizontal stretch `3,1` → `7,1` (right panel narrower).
- Left vertical stretch `4,1` → `8,1` (Send Packets dock smaller, ~1/3 of original height + one row).
- `listFilters` minimum width `300` → `175` so the right panel can actually shrink (the previous min was clamping the stretch ratio).

**Files modified:** `ui/mainwindow.ui`

### 5. Crash logging infrastructure (kept as permanent diagnostics)
- `qInstallMessageHandler` writes all qDebug/qInfo/qWarning/qCritical/qFatal output to `<HOME>/SavvyCAN_crash.log` with timestamps and source file/line. Each launch adds an `============= SavvyCAN starting =============` header.
- Windows `SetUnhandledExceptionFilter` writes the exception code, fault address, and a 32-frame stack backtrace before terminating.

**Files modified:** `main.cpp`

### 6. Stale `stopPlayback` typo in FrameSenderObject
`stopSending()` was calling `QMetaObject::invokeMethod(this, "stopPlayback", ...)` instead of `"stopSending"` — copy-paste from FramePlaybackObject. Caused a "No such method" warning at app exit and the send timer never actually stopped on shutdown. Fixed.

**Files modified:** `framesenderobject.cpp`

## Diagnostic note: TX appears to "do nothing" on a real CAN bus with only one node
A CAN frame requires at least one other node on the bus to ACK it. With only SavvyCAN talking to the Pi, frames TX, get no ACK, retry, and the controller eventually goes bus-off — visible as a couple of error frames at the start of the test, then silence. Not a SavvyCAN bug. Use `vcan0` (no-ACK virtual CAN) or add a second node to confirm the TX path.

## Distribution
- New running version: `release\SavvyCAN.exe` rebuilt May 2026.
- Crash log location: `C:\Users\Owner\SavvyCAN_crash.log` (home directory).
