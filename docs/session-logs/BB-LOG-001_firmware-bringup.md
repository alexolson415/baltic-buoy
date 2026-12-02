# BB-LOG-001 — Session Log: Firmware Repo & Linux Workstation Bring-up

| Field | Value |
|---|---|
| **Doc ID** | BB-LOG-001 |
| **Revision** | Rev C |
| **Project** | Baltic Buoy |
| **Scope** | BB-BUP step "Set up the firmware repo" and the Ubuntu workstation it depends on |
| **Period covered** | 18 Oct 2026 – 1 Dec 2026 (one chat thread, seven working sessions) |
| **Operator** | A. Olson |
| **Workstation** | StickerMutt — Dell Latitude, Ubuntu 24.04.5 LTS |
| **Unit** | Intended: XIAO ESP32-C3. Board seen at `/dev/ttyACM0` has MAC `AC:27:6E:80:55:0C`; **which board that is: [unconfirmed]** (see O-3) |
| **Related logs** | BB-LOG-002 (GitHub/SSH setup, serial access, repo publication; 11 Nov – 1 Dec 2026) |
| **Related docs** | BB-BUP Rev A; BB-FW Rev A (Firmware Repo Setup Guide). **BB-FW was not available to this thread** (see Session 7) |

**Recording rule:** an item is logged as *done* only where the operator confirmed it with terminal output or a screenshot. Steps instructed but not confirmed are marked **[unconfirmed]**. Where BB-LOG-002 recorded confirming output for an item that this thread left unconfirmed, the item is marked *confirmed in BB-LOG-002* and the original marker is kept in the session text.

**Chronology with BB-LOG-002:** the two threads overlapped. BB-LOG-002 Sessions 1–3 (SSH key, agent, udev rules) ran in parallel with Sessions 4–6 here. The local commit `d0194ba` was made after Session 6 here and **before** BB-LOG-002 Session 4, which published the repo to GitHub.

---

## Session 1 — 18 Oct 2026: Plan the firmware repo

**Goal:** Turn the BB-BUP Rev A step ("PlatformIO project, `lib_deps` pinned, tag the commit used for each test") into a working procedure.

**Done**
- Wrote the procedure: PlatformIO project, pinned `platformio.ini`, a version-stamp script, a minimal `main.cpp`, tagging rules, and the test-record fields.
- Confirmed the workstation OS: Ubuntu 24.04.5 LTS (Noble).

**Decisions**
| Decision | Rationale |
|---|---|
| Pin the **platform** as well as the libraries | The platform carries the compiler and Arduino core, which affect the binary more than any library does. BB-BUP Rev A omitted it. |
| Compile `git describe` into the firmware and print it at boot | A tag only records intent. The boot banner proves which build is actually running. A `-dirty` build used for a test is an NCR. |
| Tag **versions** (`fw-vX.Y.Z`), not individual tests; use annotated or signed tags; never move or delete one | Mirrors the "completed records are never overwritten" convention. **Conflicts with BB-FW's `bb-tst-NNN-rN` scheme.** See Session 7 and O-14. |
| One repo holds `docs/` and `firmware/` | A single commit hash then identifies matching docs and code. |
| Use the CLI; VS Code optional | Commands can be quoted exactly in procedures. |
| Authenticate to GitHub with an SSH key; optionally sign tags with SSH | Passwords aren't accepted for git operations. Implemented in BB-LOG-002 Session 1. |

**Proposed redlines to BB-BUP (for Rev B):** add the platform pin, the boot-banner check ("no `-dirty`"), and the version-selection rule (Session 5).

---

## Session 2 — 4 Nov 2026: OS updates and Claude Desktop

**Done**
- Software Updater batch: advised to install. [unconfirmed]
- **Non-conformance (workstation, not product):** an unofficial "Claude Desktop" Snap was installed from App Center. Its publisher was a third-party individual, it was v1.0.0, and it was last updated Oct 2025. Uninstall was advised. [uninstall unconfirmed]
- Installed the **official** Claude Desktop (Linux beta) from Anthropic's apt repository. Signing key fingerprint verified: `31DDDE24DDFAB679F42D7BD2BAA929FF1A7ECACE`. App installed and signed in.

**Lesson:** App Center search results are not proof of who published an app. Install vendor software from the vendor's documented repository, and verify the key fingerprint.

---

## Session 3 — 4–6 Nov 2026: Firmware (UEFI) update

**Done**
- `fwupdmgr`: **UEFI CA 2011 → 2023 updated successfully.** System Firmware (Dell BIOS) already latest. KEK CA, Windows Production PCA, Option ROM UEFI CA, SBAT: no updates offered.
- PlatformIO Core installed: `pio --version` → **6.2.0**.
- `mokutil --sb-state` was advised here [unconfirmed here]. *Confirmed in BB-LOG-002 Session 1: `SecureBoot enabled`.*

---

## Session 4 — 11–12 Nov 2026: Architecture refresher, USB cable

**Done**
- Reviewed the architecture (GitHub ⇄ local repo → PlatformIO build → USB serial → flash → MCU → peripherals) and the traceability flow.
- Cable: the laptop has USB-A and the board has USB-C, so a **USB-A to C data cable** is required. *BB-LOG-002 Session 2 recorded the same decision and adds the CC-resistor rationale.*

---

## Session 5 — 19 Nov 2026: Board detected, versions selected

**Done**
- Board enumerated at `/dev/ttyACM0`, `VID:PID=303A:1001`, `SER=AC:27:6E:80:55:0C`, "USB JTAG/serial debug unit".
- **Correction (Rev B):** Rev A recorded this as the XIAO ESP32-C3. That was an assumption. `303A:1001` is the native USB serial/JTAG ID used by **both** the C3 and the C6, so board identity is **[unconfirmed]**. The first upload settles it, because esptool prints the chip type and refuses a C3 image on a C6.
- The udev rules and `dialout` membership that made this work were set up in **BB-LOG-002 Session 3**, not in this thread.
- Board ID chosen: `seeed_xiao_esp32c3`, environment `xiao_c3`. Build flags `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=1`. A 3 s USB-serial wait was added in `setup()`.
- Registry versions read with `pio pkg show`: espressif32 8.0.0 (19 Oct 2026), RadioLib 8.0.0 (7 Nov 2026), OneWire 2.3.8, DallasTemperature 4.0.6, TinyGPSPlus 1.1.0.

**Decisions**
| Decision | Rationale |
|---|---|
| **Version rule:** latest release unless it is a fresh major version that changes APIs we write against directly | Gives a consistent, documentable basis for every pin. |
| Platform **`platformio/espressif32@8.0.0`** from the PlatformIO registry | It ships Arduino core 3.x (confirmed 3.3.12 in Session 6). **Differs from BB-FW, which specifies a pioarduino release URL.** See O-12. |
| RadioLib **7.7.1**, held back from 8.0.0 | 8.0.0 was 12 days old and reworks `begin()`. Upgrade later as a controlled change. |
| OneWire 2.3.8, DallasTemperature 4.0.6, TinyGPSPlus 1.1.0 | Latest available, each mature. |

**Issue:** `pio project init` was first run in the home folder (`~`). Running `git init` there would have tracked `~/.ssh`. Resolved in Session 6.

---

## Session 6 — 20 Nov 2026: Clean rebuild, first successful build

**Done**
- Deleted the home-folder leftovers and the first `~/projects/baltic-buoy`. Rebuilt the project with `git init` at the repo root, and `docs/` and `firmware/` (`platformio.ini`, `scripts/fw_version.py`, `src/main.cpp`, each with extensive comments).
- **`pio run` → SUCCESS in 95.25 s** (the firmware stamp read `unknown` because there were no commits yet).

**As-built firmware configuration**
| Item | Version |
|---|---|
| Platform | espressif32 8.0.0 (PlatformIO registry) |
| Arduino core | 3.3.12 (`framework-arduinoespressif32 @ 4.30312.261116`) |
| Compiler | toolchain-riscv32-esp 14.2.0+20260121 |
| Upload tool | esptool 5.4.0 |
| Libraries | RadioLib 7.7.1, OneWire 2.3.8, DallasTemperature 4.0.6, TinyGPSPlus 1.1.0 |
| Resource use | RAM 4.1 % (13,376 B), Flash 20.0 % (262,522 B) |

*The operator transcribed this table into `firmware/firmware_components`, which is tracked in `d0194ba` per BB-LOG-002 Session 4.*

**Build messages, dispositioned**
| Message | Disposition |
|---|---|
| `fatal: bad revision 'HEAD'` | Expected: no commits yet. |
| RadioLib: USB CDC debug "might stop on first sleep" | **Design note.** Sleep and power testing must log over a hardware UART. See O-7. |
| OneWire: "extra tokens at end of #undef" | Cosmetic. Prove function on core 3.3.12 with a real DS18B20 reading. |
| TinyGPSPlus: "may fall through" | Intentional. No action. |

**Not confirmed in this thread:** first commit [unconfirmed here; *confirmed in BB-LOG-002 Session 4: `d0194ba` "BB-FW: PlatformIO skeleton for XIAO ESP32-C3, pinned platform and lib_deps", clean tree*]; first upload and banner [unconfirmed]; `git config` identity [unconfirmed here; *set in BB-LOG-002 Session 1; final email value still unconfirmed there*].

---

## Session 7 — 1 Dec 2026: Log merge and reconciliation with BB-LOG-002 and BB-FW

**Done**
- Issued BB-LOG-001 Rev A, then received BB-LOG-002 Rev A and its handover from the GitHub/SSH thread.
- Numbering confirmed: **BB-LOG-001** is this thread and **BB-LOG-002** is the GitHub/SSH thread. 002's provisional number stands.
- Reconciled the two threads and found that **this thread's walkthrough was written without BB-FW Rev A** (a Claude Doc dated 3 Nov 2026). It therefore diverged from BB-FW on the platform source, environment naming, `.gitignore` location, dependency record and tag scheme. These divergences are BB-LOG-002 handover D-2 to D-5 and are carried here as O-11 to O-15.
- Identified a **sequencing defect** in the handover's next action "Tag `bb-tst-002-r1` after a clean build and flash". `fw_version.py` reads `git describe` at build time, so a tag created after the build never appears in the banner. Required order: commit → clean tree → **tag → build and flash** → banner shows the tag → record. *(Rev C: BB-FW Rev A Step 7 already had the correct order, tag then rebuild. The defect was only in the handover's summary.)*
- **Rev C:** operator decided P-1 to P-5, all Option A. BB-FW Rev A was then read in full (it had been located as a claude.ai Doc) and issued as **BB-FW Rev B** (Markdown, for `docs/procedures/`).
- **Rev C:** P-3 was refined on reading BB-FW. Its environments are *program × board*, so names are now `BOARD-PROGRAM` (`c3-bringup-esp32`, `c6-bringup-esp32`): still board-named, as decided, plus the program.
- **Rev C:** BB-FW defines a per-program source layout (`src/bringup-esp32/`), a richer first program that prints chip model and MAC, a root `.gitignore` with `secrets.h`, and generated `DEPENDENCIES.txt`. The as-built repo differs on all of these. A one-time migration is defined in BB-FW Rev B §5a and must be done before the first tagged test.

**Decisions made (1 Dec 2026, operator)**
| # | Decision |
|---|---|
| P-1 | BB-FW is the controlling procedure (now Rev B) |
| P-2 | Platform from the PlatformIO registry, `platformio/espressif32@8.0.0` |
| P-3 | Environments named `BOARD-PROGRAM` (refined, see above) |
| P-4 | Firmware version tags `fw-vMAJOR.MINOR.PATCH`; test records cite the tag |
| P-5 | `.gitignore` at the repo root |

**Decisions pending (operator)**
| # | Question | Recommendation from this thread | Basis |
|---|---|---|---|
| P-1 | Controlling procedure for repo and firmware setup | **BB-FW**, revised to absorb this log's decisions | One procedure per step. Two guides diverged. |
| P-2 | Platform: registry `espressif32@8.0.0` or pioarduino URL | **Registry 8.0.0**, and revise BB-FW | [Likely] pioarduino was needed while the official platform lacked core 3.x. Official 8.0.0 now ships 3.3.12, and a registry pin is exact and verifiable with `pio pkg show`. |
| P-3 | Environment names | **Board-named** (`xiao_c3`, later `c6_base`), and revise BB-FW | Names should identify the hardware target when two boards share one repo. |
| P-4 | Tag scheme: `fw-vX.Y.Z` or `bb-tst-NNN-rN` | **`fw-vX.Y.Z`**, with the test record citing the tag and SHA | One tag per firmware build, not per test. The banner names firmware, not a test. Either is workable, but pick one and write it into BB-FW. |
| P-5 | `.gitignore` location | **Repo root** (`git mv firmware/.gitignore .gitignore`) | Needed once `docs/` and `records/` exist. Patterns without a slash match at any depth. |

---

## Lessons learned

1. **Verify publishers, not names.** A "Claude Desktop" in App Center was a third-party build.
2. **Run `pio project init` only inside the project folder.** Never initialise a project or repo in `~`.
3. **Read versions from the registry; don't take them from memory or tutorials.** An earlier estimate of espressif32 6.10.0 was wrong; the registry showed 8.0.0.
4. **Placeholders in commands need a clear notation.** `<file>` is interpreted by bash as redirection. Use `YOUR-VALUE-HERE`.
5. **Compiler warnings get a written disposition.**
6. **A USB ID identifies an interface, not a board.** `303A:1001` is shared by the C3 and C6. Confirm identity from the esptool chip report. (Added Rev B.)
7. **One controlling procedure per step.** Running two chats against the same task without sharing the governing document (BB-FW) produced diverging instructions. Attach the controlling doc to every chat that works the step. (Added Rev B.)
8. **The version stamp is taken at build time.** Tag before building, or the banner can't prove the tag. (Added Rev B.)

---

## Open items

| # | Item | Status | Notes |
|---|---|---|---|
| O-1 | First commit | **Closed** | `d0194ba` (BB-LOG-002 S4) |
| O-2 | First upload: record "Hash of data verified", chip type and MAC | Open | Also closes O-3 |
| O-3 | Board identity for MAC `AC:27:6E:80:55:0C` | Open | Same item as BB-LOG-002 O-3 |
| O-4 | `mokutil --sb-state` | **Closed** | `SecureBoot enabled` (BB-LOG-002 S1) |
| O-5 | Confirm the unofficial Claude Desktop Snap was uninstalled | Open | Workstation |
| O-6 | GitHub remote and first push | **Closed** | `1bed596` pushed, `main` tracks `origin/main` (BB-LOG-002 S4) |
| O-7 | UART debug path for sleep and power testing | Open | From the RadioLib build warning |
| O-8 | Prove OneWire on core 3.3.12 with a real DS18B20 | Open | BB-TST record |
| O-9 | Add the USB-A to C data cable to the bench tooling list | Open | |
| O-10 | Record the as-built configuration and MAC in the BOM and BB-001 traveler | Open | `firmware_components` exists; generated `DEPENDENCIES.txt` pending (O-13) |
| O-11 | Decide P-1 to P-5, then issue BB-FW Rev B | **Closed** (Rev C) | BB-FW Rev B issued 1 Dec 2026; commit to `docs/procedures/` |
| O-12 | Platform source (P-2) | **Closed** (Rev C) | Registry `espressif32@8.0.0` |
| O-17 | Carry out the BB-FW Rev B §5a migration (root `.gitignore`, `src/bringup-esp32/`, `platformio.ini`, retire `firmware_components`, `DEPENDENCIES.txt`, `README.md`) | Open | Before the first tagged test |
| O-18 | First C6 build: confirm `esp32-c6-devkitc-1` is in platform 8.0.0, and which USB port gives serial | Open | BB-FW Rev B Step 6 |
| O-13 | Generate `DEPENDENCIES.txt` (`cd firmware && pio pkg list > DEPENDENCIES.txt`); retire or keep `firmware_components` | Open | BB-LOG-002 O-6 |
| O-14 | Tag scheme (P-4), and fix the tag-after-build sequencing in the handover's next actions | Open | Before any tagged test |
| O-15 | Create the `docs/` + `records/` layout and `README.md`; file BB-LOG-001 and BB-LOG-002 under `docs/session-logs/` | Open | BB-LOG-002 O-8 |
| O-16 | BB-BUP Rev B redlines: platform pin, banner check, version rule | Open | Fold into O-11 if BB-FW becomes controlling |

---

## Revision history

| Rev | Date | Change | By |
|---|---|---|---|
| A | 01 Dec 2026 | Initial issue, compiled from the firmware-bringup chat thread | AO |
| B | 01 Dec 2026 | Merged with BB-LOG-002: corrected the unit identity to unconfirmed; added cross-references; closed O-1, O-4, O-6 on BB-LOG-002 evidence; added Session 7 (reconciliation, pending decisions P-1 to P-5, tag sequencing defect); added lessons 6–8 and O-11 to O-16 | AO |
| C | 01 Dec 2026 | Recorded the operator's decisions P-1 to P-5 (all Option A) and the P-3 refinement (`BOARD-PROGRAM`); noted BB-FW Rev A Step 7 order was correct; BB-FW Rev B issued; closed O-11 and O-12; added O-17 (migration) and O-18 (C6 checks) | AO |
