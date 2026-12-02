# BB-FW — Firmware Repo Setup Guide

| Field | Value |
|---|---|
| **Doc ID** | BB-FW |
| **Revision** | Rev B |
| **Date** | 1 Dec 2026 |
| **Owner** | A. Olson |
| **Status** | Controlling procedure for repository and firmware build setup (decision P-1) |
| **Parent** | BB-BUP Step 0, procedure item 5 |
| **Supporting records** | BB-LOG-001 Rev B, BB-LOG-002 Rev A |

**Goal:** every test record can name the exact firmware that ran, and anyone can rebuild that firmware later from the repo alone.

---

## Changes from Rev A (redline summary)

| # | Section | Rev A | Rev B | Basis |
|---|---|---|---|---|
| 1 | §2, §5 Step 2 | Platform from a pioarduino release URL | Platform from the PlatformIO registry: `platformio/espressif32@8.0.0` | P-2. Official 8.0.0 ships Arduino core 3.3.12 (BB-LOG-001 S6), so the Rev A reason for pioarduino (official platform stuck on core 2.x) no longer applies |
| 2 | §2, §5 Step 2 | Environments named by role: `node-bringup-esp32`, `base-bringup-esp32`; profiles `[node]`, `[base]` | Named by board and program: `c3-bringup-esp32`, `c6-bringup-esp32`; profiles `[c3]`, `[c6]` | P-3. Roles can change; the chip on the bench can't |
| 3 | §2, §5 Step 7, §6 | Per-test tags: `bb-tst-NNN-rN` | Firmware version tags: `fw-vMAJOR.MINOR.PATCH`. The test record cites the tag | P-4 |
| 4 | §3 | Prerequisites partly unticked; no Linux serial setup | Prerequisites as completed on StickerMutt, including udev rules, `dialout`, and SSH agent handling | BB-LOG-002 S1–S3 |
| 5 | §5 Step 1 | `git init` + `remote add` against an empty GitHub repo | Clone if the remote has commits; fetch-and-merge an existing local repo (as was done) | BB-LOG-002 S4, D-1 |
| 6 | §5 Step 2 | XIAO USB-CDC flag optional, "[Guessing]" | C3 USB flags stated explicitly in the `[c3]` profile | BB-LOG-001 S5 |
| 7 | §5 Step 4 | Version stamp via `build_flags = !python …` printing a flag | Version stamp via `extra_scripts = pre:scripts/fw_version.py` (SCons `CPPDEFINES`) | As built and proven in BB-LOG-001 S6; avoids shell-quoting issues |
| 8 | §5 Step 3 | Library versions to be filled in | Pins recorded, with the version-selection rule | BB-LOG-001 S5 |
| 9 | New §5a | — | Migration of the existing repo to the Rev B layout | Repo built before Rev A was consulted |
| 10 | §6 | Test-record fields | Adds Arduino core version, esptool chip/MAC/hash line, environment | Traceability |
| 11 | §9 | Troubleshooting | Adds `pio` not found, `ttyACM0` permissions, git hang on a locked SSH key | BB-LOG-001/002 |

---

## 1. Why this matters

[Likely] Without this setup, a test record that says "radio test passed" can't be verified. A library update next month could change behaviour silently, and you wouldn't be able to tell whether a later failure is new hardware trouble or new code.

The oceanographic parallel is direct: a CTD cast only means something with the instrument serial, firmware version and calibration sheet attached. **The firmware tag on the test record is the firmware's calibration sheet.**

| Requirement | How it's met |
|---|---|
| Same source code | A git commit, frozen by a tag that never moves |
| Same libraries | `lib_deps` pinned to exact versions, not ranges |
| Same core and compiler | Platform pinned to an exact registry release |
| Proof of what ran | The firmware prints its version, chip and MAC at boot; the serial log goes on the test record |
| No hidden edits | Builds with uncommitted changes announce themselves as `-dirty` and don't count |

The same tag name appears in git, in the firmware's boot output, and on the record, so all three can be checked against each other.

## 2. Concepts in five minutes

| Term | Meaning | In this project |
|---|---|---|
| Toolchain | Compiler, linker and flashing tools that turn C++ into a binary for one chip family | Supplied by the platform |
| Platform | PlatformIO's package for a chip family: toolchain, build scripts, board definitions | `platformio/espressif32@8.0.0` (registry) |
| Framework | The programming API your code uses | Arduino, on Arduino-ESP32 core 3.3.12 |
| Board | Pin map, flash size and upload settings for one physical board | `seeed_xiao_esp32c3`, `esp32-c6-devkitc-1` |
| Environment (`env`) | One named build: board + settings + which program | `BOARD-PROGRAM`, e.g. `c3-bringup-esp32` |
| Library (`lib_deps`) | Third-party code fetched by version | RadioLib, OneWire, DallasTemperature, TinyGPSPlus |
| Tag | A permanent, human-readable name for one commit | `fw-v0.1.0` |

**Semantic versioning, briefly.** Versions read MAJOR.MINOR.PATCH. `@^7.1.0` means "7.1.0 or any newer 7.x", so your build can change under you. `@7.1.0` means exactly that version. This guide always uses the exact form.

**Version-selection rule.** Take the latest release unless it is a fresh major version that changes APIs we write against directly. Record the reason for every exception in a comment in `platformio.ini`. (Current exception: RadioLib held at 7.x; 8.0.0 was released Nov 2026 with a reworked `begin()` API.)

## 3. Prerequisites (StickerMutt, Ubuntu 24.04)

- [x] **PlatformIO Core** via the official installer script (`get-platformio.py`), with `pio` linked into `~/.local/bin`. Don't use `pip install platformio`: Ubuntu 24.04 blocks system-wide pip under PEP 668.
- [x] **git identity:** `git config --global user.name` and `user.email` set to the GitHub **noreply** address. The repo is public, and commit history is permanent. *(Final email value to confirm: BB-LOG-002 O-1.)*
- [x] **GitHub SSH key** (ed25519, passphrase-protected, one key per machine) registered on GitHub. `gh` CLI on the SSH protocol.
- [x] **SSH agent:** terminals are pinned to the gcr agent in `~/.bashrc`. **Run `ssh-add ~/.ssh/id_ed25519` once after each login**, otherwise git hangs on a hidden GUI unlock prompt.
- [x] **Linux serial access:** PlatformIO udev rules in `/etc/udev/rules.d/99-platformio-udev.rules`, and the user in `dialout` (and `plugdev`). Log out and back in after changing groups.
- [x] **USB-A to USB-C data cable** (StickerMutt has USB-A only; charge-only cables fail silently).
- [x] **GitHub repo** `alexolson415/baltic-buoy` (public, with LICENSE). *(License type to confirm: BB-LOG-002 O-12.)*

## 4. Repository layout

One repository holds firmware and documentation. One PlatformIO project builds every bring-up program for both boards.

```
baltic-buoy/
├── README.md
├── LICENSE
├── .gitignore                 repo root (P-5)
├── docs/
│   ├── procedures/            BB-FW, BB-BUP (controlled, revised)
│   ├── templates/             BB-TRV, BB-BOM, BB-WMC, BB-TST, BB-NCR, BB-ACC (blank)
│   └── session-logs/          BB-LOG-NNN
├── records/
│   └── BB-001/                completed paperwork for one unit; never overwritten
└── firmware/
    ├── platformio.ini
    ├── DEPENDENCIES.txt       generated resolved package list, regenerated per release
    ├── scripts/
    │   └── fw_version.py      stamps the git version into the build
    ├── include/
    │   ├── secrets.example.h  committed template (add when TTN keys are needed)
    │   └── secrets.h          real keys, never committed
    ├── lib/
    │   └── bb_common/         shared code: pin map, payload format (add when needed)
    └── src/
        ├── bringup-esp32/main.cpp
        ├── bringup-radio-id/main.cpp     (later BB-BUP steps)
        └── ...                one folder per BB-BUP program
```

Each folder under `src/` is one program from BB-BUP (`fw/bringup-esp32` in the procedure = `firmware/src/bringup-esp32/`). Each environment compiles exactly one of them, selected with `build_src_filter`.

**Templates vs records.** `docs/templates/` holds blank controlled forms that get new revisions. `records/BB-00N/` holds filled-in forms for one unit. Records are only ever added to; corrections are made by strike-through, initials and date, as on paper.

## 5. Walkthrough

### Step 1 — Get the repo onto the workstation

**If the GitHub repo already has commits** (e.g. it was created with a LICENSE):

```bash
cd ~/projects
git clone git@github.com:alexolson415/baltic-buoy.git
```

**If a local repo already exists and GitHub has an initial commit** (what happened here; BB-LOG-002 S4):

```bash
cd ~/projects/baltic-buoy
git remote add origin git@github.com:alexolson415/baltic-buoy.git
git fetch origin
git merge origin/main --allow-unrelated-histories
git push -u origin main
```

Only if the GitHub repo is **completely empty** should you use `git init -b main` plus `git remote add`.

Check for existing work (`ls ~/projects`) before cloning. Never run `git init` or `pio project init` in your home folder.

### Step 2 — Write `platformio.ini`

`firmware/platformio.ini`:

```ini
; Baltic Buoy firmware (BB-FW Rev B) — PlatformIO configuration
; Every value that affects the binary is pinned exactly. Changing any line
; here is a controlled change: commit it with a reason, regenerate
; DEPENDENCIES.txt, re-run affected tests.
;
; Version rule: take the latest release unless it is a fresh major
; version that changes APIs we write against directly.
; RadioLib held at 7.x (8.0.0 released Nov 2026, reworked begin() API).
;
; Keep comments on their own lines, never at the end of a value or
; inside a multi-line list.

[platformio]
default_envs = c3-bringup-esp32

; ---- shared by every environment ----
[env]
platform  = platformio/espressif32@8.0.0
framework = arduino
monitor_speed = 115200
lib_deps =
    jgromes/RadioLib@7.7.1
    paulstoffregen/OneWire@2.3.8
    milesburton/DallasTemperature@4.0.6
    mikalhart/TinyGPSPlus@1.1.0
extra_scripts = pre:scripts/fw_version.py

; ---- board profiles ----
; XIAO ESP32-C3: route Serial to the native USB-C port.
[c3]
board = seeed_xiao_esp32c3
build_flags =
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1

; ESP32-C6-DevKitC-1: check which USB port is used (see Step 6 note).
[c6]
board = esp32-c6-devkitc-1

; ---- one environment per program per board: BOARD-PROGRAM ----
[env:c3-bringup-esp32]
extends = c3
build_src_filter = +<bringup-esp32/>

[env:c6-bringup-esp32]
extends = c6
build_src_filter = +<bringup-esp32/>
```

As later BB-BUP steps arrive, add a pair of environments for each new program (`c3-bringup-radio-id`, `c6-bringup-radio-id`, and so on) by copying a pair and changing the folder name.

### Step 3 — Pin the exact versions

Don't copy version numbers from a tutorial, including this one. Look them up on the day and record what you chose:

```bash
for p in platformio/espressif32 jgromes/RadioLib paulstoffregen/OneWire milesburton/DallasTemperature mikalhart/TinyGPSPlus; do echo "== $p"; pio pkg show "$p" | head -n 8; done
```

(The `BrokenPipeError` lines this prints are harmless: `head` stops reading early.)

Write each pin as `owner/Name@x.y.z`, with no `^`, no `~` and no range. Apply the version-selection rule from §2.

**Pins as of Rev B (looked up 19 Nov 2026):**

| Package | Pinned | Latest at lookup | Note |
|---|---|---|---|
| platformio/espressif32 | 8.0.0 | 8.0.0 | Ships Arduino core 3.3.12 |
| jgromes/RadioLib | 7.7.1 | 8.0.0 | Held: fresh major release, API change |
| paulstoffregen/OneWire | 2.3.8 | 2.3.8 | |
| milesburton/DallasTemperature | 4.0.6 | 4.0.6 | |
| mikalhart/TinyGPSPlus | 1.1.0 | 1.1.0 | |

After the first successful build, freeze what was actually resolved, including the framework and toolchain:

```bash
cd ~/projects/baltic-buoy/firmware
pio pkg list -e c3-bringup-esp32 > DEPENDENCIES.txt
```

[Likely] PlatformIO has no lockfile of its own, so this committed, generated list is the evidence of the exact package set. Don't keep a hand-written copy alongside it.

### Step 4 — Stamp the version into every build

`firmware/scripts/fw_version.py` (unchanged from the as-built file in BB-LOG-001 S6):

```python
Import("env")
import subprocess

def describe():
    try:
        return subprocess.check_output(
            ["git", "describe", "--tags", "--always", "--dirty"],
            cwd=env["PROJECT_DIR"]).decode().strip()
    except Exception:
        return "unknown"

env.Append(CPPDEFINES=[("FW_VERSION", env.StringifyMacro(describe()))])
```

`git describe` returns the tag name when the commit is tagged; otherwise tag + commits since + short hash, or just the short hash if there are no tags; plus `-dirty` if anything tracked is uncommitted. **It runs at build time, so the tag must exist before you build.**

### Step 5 — The first program: `bringup-esp32`

`firmware/src/bringup-esp32/main.cpp`:

```cpp
// BB-BUP Step 2: prove the MCU is alive and identify it.
#include <Arduino.h>
#include <esp_mac.h>
#include <esp_system.h>

#ifndef FW_VERSION
#define FW_VERSION "unknown"
#endif

static const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "power-on";
    case ESP_RST_SW:        return "software";
    case ESP_RST_PANIC:     return "panic";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "watchdog";
    case ESP_RST_DEEPSLEEP: return "deep-sleep wake";
    case ESP_RST_BROWNOUT:  return "brownout";
    default:                return "other";
  }
}

void setup() {
  Serial.begin(115200);
  // Native USB re-enumerates after reset; wait up to 3 s for a listener,
  // but never block a unit that has no laptop attached.
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) { delay(10); }

  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);

  Serial.println("=== BB bring-up: esp32 ===");
  Serial.printf("fw_version : %s\n", FW_VERSION);
  Serial.printf("chip       : %s rev %d\n", ESP.getChipModel(), ESP.getChipRevision());
  Serial.printf("mac        : %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.printf("flash      : %u bytes\n", ESP.getFlashChipSize());
  Serial.printf("reset      : %s\n", resetReason());
  Serial.printf("free heap  : %u bytes\n", ESP.getFreeHeap());
}

void loop() {
  Serial.printf("alive %lu s\n", millis() / 1000);
  delay(2000);
}
```

The `chip` and `mac` lines identify the physical board. Cross-check them against esptool's connect output and the USB serial number (`SER=` in `pio device list`). The XIAO ESP32-C3 has no user LED, so this program reports by serial only.

### Step 6 — Build, flash, watch

```bash
cd ~/projects/baltic-buoy/firmware
pio run -e c3-bringup-esp32                          # build only
pio run -e c3-bringup-esp32 -t upload -t monitor     # build, flash, then watch
```

- Only one program can hold the serial port. Quit the monitor (Ctrl+C) before uploading separately.
- In the upload output, note the **chip type**, the **MAC**, and **"Hash of data verified"**. esptool refuses to write a C3 image onto a C6.
- If the XIAO won't connect: hold **B**, tap **R**, release **B** (download mode), then upload again.
- To save the serial log as test evidence: `pio device monitor -f time -f log2file`.

Repeat with `-e c6-bringup-esp32` for the C6 board. **First C6 build checks** [Guessing on both until tried]: confirm `esp32-c6-devkitc-1` is in platform 8.0.0 (`pio boards esp32-c6`). Confirm which of the DevKitC's two USB-C ports gives serial output; the board-definition defaults may need USB flags like the `[c3]` profile.

The first build downloads the platform and toolchain and takes several minutes. Later builds are fast.

### Step 7 — Commit, tag, build, flash, record

The order matters, because the version is stamped at build time:

```bash
cd ~/projects/baltic-buoy
git status                    # must show a clean tree
git add -A
git commit -m "bringup-esp32: first program, pinned platform and libraries"
git push

git tag -s fw-v0.1.0 -m "fw-v0.1.0: bringup-esp32 for BB-BUP Step 2"   # -a if not signing
git push origin fw-v0.1.0

cd firmware
pio run -e c3-bringup-esp32 -t upload -t monitor    # banner must read fw_version : fw-v0.1.0
```

**Tag scheme (P-4):** `fw-vMAJOR.MINOR.PATCH`.

| Bump | When |
|---|---|
| PATCH | Bug fix, no behaviour change at the interface |
| MINOR | New program or feature, or a pin change |
| MAJOR | A change that breaks the payload format or the base-node interface |

- Re-running a test on the **same** firmware needs no new tag. The test record cites the same tag.
- Changed firmware gets a new version and a new tag, even for a one-line fix.
- Tags are annotated (`-a`) or signed (`-s`), so they carry who and when.

**Rules that make tags trustworthy**

- Never move or delete a pushed tag. A mistake gets a new version and a note on the record.
- Never run a recorded test on a `-dirty` build. If the banner says `-dirty`, stop, commit, tag, reflash.
- Never commit `secrets.h`. If a key is ever committed, rotate it in the TTN console; deleting the file doesn't remove it from history.

## 5a. Migration from the as-built repo (one-time, Rev B)

The repo was built before Rev A was consulted (BB-LOG-001 S7). These steps bring it into the Rev B layout. Do them in one commit, **before** the first tagged test.

```bash
cd ~/projects/baltic-buoy

# 1. .gitignore to repo root (P-5), then replace its contents with §5a-1 below
git mv firmware/.gitignore .gitignore

# 2. Program folder layout
mkdir -p firmware/src/bringup-esp32
git mv firmware/src/main.cpp firmware/src/bringup-esp32/main.cpp
#    then replace its contents with the Step 5 program

# 3. Replace firmware/platformio.ini with the Step 2 file

# 4. Retire the hand-written component list (superseded by generated DEPENDENCIES.txt)
git rm firmware/firmware_components

# 5. Document folders
mkdir -p docs/procedures docs/templates records/BB-001
#    git does not track empty folders: add a README.md or the first document to each
```

**§5a-1 Root `.gitignore` contents:**

```text
# PlatformIO build output and caches (any depth)
.pio/

# Editor state
.vscode/.browse*
.vscode/c_cpp_properties.json
.vscode/launch.json

# Secrets: TTN keys never enter git history
firmware/include/secrets.h

# OS clutter
.DS_Store
```

Then build, generate the dependency list, check, and commit:

```bash
cd ~/projects/baltic-buoy/firmware
pio run -e c3-bringup-esp32
pio pkg list -e c3-bringup-esp32 > DEPENDENCIES.txt
cd ..
git status            # .pio/ must NOT appear; check the renames are listed
git add -A
git commit -m "Adopt BB-FW Rev B layout: root .gitignore, per-program src, board-program envs, DEPENDENCIES.txt"
git push
```

Also add a root `README.md`: what the buoy is, the repo layout (§4), how to build (`pio run -e c3-bringup-esp32`), and pointers into `docs/`.

## 6. What goes on the test record

Add these fields to every BB-TST record (they extend Appendix B of BB-BUP):

| Field | Example |
|---|---|
| Firmware tag | `fw-v0.1.0` |
| Commit (short hash) | `3f9c2a1` (`git rev-parse --short HEAD`) |
| Build environment | `c3-bringup-esp32` |
| Boot banner `fw_version` | `fw-v0.1.0` (must match the tag; must not end in `-dirty`) |
| Boot banner `chip` / `mac` | `ESP32-C3 rev …` / `AC:27:6E:80:55:0C` |
| Platform / Arduino core | `espressif32@8.0.0` / core 3.3.12 |
| Dependency snapshot | `firmware/DEPENDENCIES.txt` at that commit |
| esptool | Chip type, MAC, "Hash of data verified" seen (Y/N) |
| Serial log | Saved file name (`log2file`), attached to the record |

## 7. Acceptance for this setup

- [x] Repo on GitHub with license *(type to confirm)*
- [ ] `.gitignore` at the repo root; `README.md` present
- [ ] `platformio.ini` uses an exact registry platform pin and exact `@x.y.z` library pins
- [ ] `c3-bringup-esp32` and `c6-bringup-esp32` both build without errors
- [ ] Boot banner on each board shows a clean tag (no `-dirty`), and chip and MAC match esptool
- [ ] `DEPENDENCIES.txt` generated and committed
- [ ] First tag `fw-v0.1.0` pushed and recorded on BB-TST-002

## 8. Later improvements (not needed for Bench v0.1)

- **Continuous integration:** a GitHub Actions workflow that builds every environment on each push, so a broken pin is caught before the bench.
- **CHANGELOG.md:** one line per pin change or behaviour change, keyed to `fw-v` tags.
- **Hardware UART debug path:** a USB-to-serial adapter on TX/RX for sleep and power testing. The native USB serial drops during deep sleep (RadioLib build warning; BB-LOG-001 O-7).
- **Zephyr port:** the follow-on handover suggests Zephyr for portability to STM32. Keep sensor logic in `lib/bb_common` behind a thin hardware layer now, so that move stays cheap.

## 9. Quick troubleshooting

| Symptom | Likely cause | First check |
|---|---|---|
| `pio: command not found` | `~/.local/bin` not on PATH in this shell | `source ~/.profile`, or log out and back in |
| `Permission denied` on `/dev/ttyACM0` | Not in `dialout`, or groups not refreshed | `groups`; log out and back in |
| No `/dev/ttyACM0` or `ttyUSB0` at all | Charge-only cable | `lsusb` before and after plugging in; swap cable |
| `Unknown board ID` for the C6 | Board not in the pinned platform | `pio boards esp32-c6` |
| `fw_version : unknown` | No commits yet, or git failed | `git describe --tags --always --dirty` by hand |
| Banner shows a hash, not the tag | Tagged **after** building | Rebuild and reflash after tagging |
| Banner ends in `-dirty` | Uncommitted changes | `git status`; commit, tag, reflash |
| Upload fails on XIAO | Not in download mode, or monitor holding the port | Quit the monitor; B + R sequence |
| `git push` / `ls-remote` hangs | SSH key locked behind a hidden GUI prompt | `ssh-add ~/.ssh/id_ed25519` in the terminal |
| Library resolves to an unexpected version | A range (`^`) slipped in | `lib_deps` lines; `pio pkg list` |

## Revision history

| Rev | Date | Change | By |
|---|---|---|---|
| A | 3 Nov 2026 | Initial release; library and platform pins to be filled at first build | A. Olson |
| B | 1 Dec 2026 | Decisions P-1 to P-5 applied: registry platform `espressif32@8.0.0`; `BOARD-PROGRAM` environment names; `fw-vX.Y.Z` tag scheme; root `.gitignore`. Prerequisites updated from BB-LOG-002; Step 1 clone/merge; C3 USB flags; `extra_scripts` version stamp; pins recorded; new §5a migration; test-record and troubleshooting rows added. See the redline summary at the top. | A. Olson |
