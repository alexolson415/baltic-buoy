# BB-LOG-003 — Session Log: BB-FW Rev B Filing and Repo Migration

| Field | Value |
|---|---|
| **Doc ID** | BB-LOG-003 |
| **Revision** | Rev B |
| **Project** | Baltic Buoy |
| **Scope** | Filing BB-FW Rev B; closing unconfirmed workstation items; BB-FW Rev B §5a migration |
| **Period covered** | 2 Dec 2026 (one session) |
| **Operator** | A. Olson |
| **Workstation** | StickerMutt — Dell Latitude, Ubuntu 24.04.5 LTS |
| **Related logs** | BB-LOG-001 Rev C (decisions P-1 to P-5), BB-LOG-002 Rev A |
| **Controlling procedure** | BB-FW Rev B (`docs/procedures/BB-FW_firmware-repo-setup.md`) |

**Recording rule:** an item is logged as *done* only where the operator confirmed it with terminal output. Otherwise it is marked **[unconfirmed]**.

---

## Session 1 — 2 Dec 2026

### Done

**Push check and document filing**
- `git fetch` hung. Cause: the SSH key was locked, and its unlock prompt was hidden behind a GUI dialog. Fixed with `ssh-add ~/.ssh/id_ed25519`, after which `git fetch` ran and the working tree was in sync with `origin/main`.
- Found that the BB-FW Rev B filing had never happened: the new files had not been downloaded on StickerMutt. Downloaded them, copied them into place, verified `BB-LOG-001` reads **Rev C**, then committed and pushed **`99c1a17`** "docs: issue BB-FW Rev B; BB-LOG-001 Rev C".
- Earlier commit **`a48ed67`** "Move .gitignore to repo root (decision P-5)" was already on `origin/main`. It's recorded here because it predates this session's `git log`.

**Closed workstation checks**
| Check | Result | Closes |
|---|---|---|
| `git config --global --get user.email` | GitHub noreply address `…+alexolson415@users.noreply.github.com` (ID redacted by operator when pasting) | BB-LOG-002 O-1 |
| `head -3 LICENSE` | MIT License, © 2026 Alex Olson | BB-LOG-002 O-12 |
| `snap list \| grep -i claude` | No output: unofficial Snap removed | BB-LOG-001 O-5 |
| `ls -d ~/baltic-buoy` | No output: redundant clone removed | BB-LOG-002 O-2 |

**BB-FW Rev B §5a migration**
- Downloaded six prepared files and applied the migration in three verified chunks:
  - Root `.gitignore` replaced with the §5a-1 contents.
  - `git mv firmware/src/main.cpp firmware/src/bringup-esp32/main.cpp`, then the contents replaced with the BB-FW `bringup-esp32` program.
  - `firmware/platformio.ini` replaced with the Rev B file: `[env]` common section, `[c3]`/`[c6]` profiles, environments `c3-bringup-esp32` and `c6-bringup-esp32`.
  - `git rm firmware/firmware_components`.
  - Added root `README.md`, `docs/templates/README.md` and `records/BB-001/README.md`.
- `pio run -e c3-bringup-esp32` → **SUCCESS in 86.55 s**. RAM 4.1 % (13,464 B), Flash 20.4 % (266,760 B). Output path is now `.pio/build/c3-bringup-esp32/`.
- Two new warnings came from **our own code**: `format '%u' expects … 'unsigned int', but argument 3 has type 'uint32_t' {aka 'long unsigned int'}` on the `flash` and `free heap` lines. Fixed to `%lu` with an `(unsigned long)` cast. Rebuild **SUCCESS in 7.00 s**, no `main.cpp` warnings.
- `pio pkg list -e c3-bringup-esp32 > DEPENDENCIES.txt` generated it. It records `framework-arduinoespressif32 @ 4.30312.261116` (core 3.3.12).
- Verified before committing:
  - `git status`: rename and delete staged; no `.pio/` listed.
  - `git check-ignore -v firmware/include/secrets.h` → `.gitignore:13`.
  - The core version appears in `DEPENDENCIES.txt`.
- Committed and pushed **`c0108ff`** "Adopt BB-FW Rev B layout: root .gitignore, per-program src, BOARD-PROGRAM envs, DEPENDENCIES.txt, READMEs; fix %lu printf format". `HEAD -> main, origin/main` confirmed.

**Not done in this session:** first flash of `bringup-esp32`, so board identity is still [unconfirmed].

### Decisions

| Decision | Rationale |
|---|---|
| Apply the §5a migration as **one commit**, before any tag | A single reversible change and a single reference point. Tags never move, so tagging first would freeze the old layout as `fw-v0.1.0`. |
| Fix our own compiler warnings **before** committing | Known defects shouldn't ship in a release-bound program. Library warnings stay dispositioned in BB-LOG-001. |
| **Defer** pinning the Arduino framework with `platform_packages` to BB-FW Rev C | The migration commit should be exactly the state that was verified. `DEPENDENCIES.txt` already detects any drift. |
| Paste multi-command blocks in **chunks**, checking each | Bash keeps running after an error in a pasted block, which can leave the repo half-changed. |

### Issues

| # | Symptom | Root cause | Resolution |
|---|---|---|---|
| 1 | `git fetch` hung with a blinking cursor | SSH key locked; GUI unlock prompt hidden | `ssh-add ~/.ssh/id_ed25519`, once per login |
| 2 | `git log -- oneline -3` printed nothing | A space after `--`; a bare `--` means "file names follow" | `git log --oneline -3` |
| 3 | `cp … docs/procedures/` failed from `docs/session-logs/` | Paths are relative to the current folder | Run from the repo root |
| 4 | BB-FW Rev B files missing from `~/Downloads` | Downloaded on another device, or not at all | Download on StickerMutt itself |
| 5 | `%u` / `uint32_t` format warnings in `bringup-esp32` | Format specifier carried over from BB-FW Rev A; `uint32_t` is `unsigned long` on this toolchain | Fixed in `c0108ff`. **BB-FW Rev B Step 5 still shows `%u`: procedure defect, to be corrected in Rev C** |
| 6 | `DEPENDENCIES.txt` shows the platform requiring the framework at `~4.30312.0` | The platform manifest uses a patch-level range | Detected by `DEPENDENCIES.txt`; prevention via `platform_packages` pin proposed for Rev C |

### Close-out (added Rev B)

- BB-LOG-003 Rev A and the updated session-logs index committed and pushed as **`6d77ac2`**. `HEAD -> main, origin/main` confirmed. **Final state of this chat: `6d77ac2`, clean tree.**
- Added a **"SUPERSEDED — DO NOT USE"** banner at the top of the claude.ai Doc "Baltic Buoy — Firmware Repo Setup Guide (BB-FW Rev A)", pointing to Rev B in the repo. The rest of the Doc is unchanged. Closes O-5.
- Handover to the next chat written, then revised after a completeness check against this chat: added carried open items (§4) and lessons and pitfalls (§5), and expanded the attach list to include BB-LOG-001 Rev C and BB-LOG-003. Both handover files are stored privately in `~/Documents/baltic-buoy-private/handovers/`. They are kept out of the public repo by design.
- Cleared all project files from `~/Downloads` after confirming each one was in the repo or superseded. The Downloads copy of `main.cpp` was the pre-fix `%u` version.
- Decision: **start a new chat** for the next phase. This chat's length had degraded the assistant's recall of early detail, and that contributed to the BB-FW divergence. The handover plus the logs carry the state forward.

---

## Lessons learned

1. **A file in the chat is not a file on the workstation.** Download on the machine that holds the repo, and check `ls -lt ~/Downloads` before copying.
2. **Read the build log for our own warnings, not just `[SUCCESS]`.** A green build can still carry defects in our code.
3. **Pinning the platform doesn't pin everything under it.** Platform manifests use ranges internally, and the generated dependency list is what reveals them.
4. **`git status` before `commit` is the inspection step.** Staged (from `git mv`/`git rm`) and unstaged (from `cp`) changes look different but are all collected by `git add -A`.
5. **A log written before the session ends will miss the close-out.** File the log last, or plan for a close-out revision. (Added Rev B.)
6. **Check a handover for completeness against the chat before relying on it.** The first draft carried state and next actions but not the lessons or the carried open items. (Added Rev B.)

---

## Open items

**Closed this session:** BB-LOG-001 O-5, O-17 (migration done); BB-LOG-002 O-1, O-2, O-12; BB-LOG-002 O-4, O-5, O-6, O-7 (all resolved by P-1 to P-5 and `c0108ff`).

| # | Item | Notes |
|---|---|---|
| O-1 | **First flash of `bringup-esp32`** (untagged): record esptool chip type, MAC and "Hash of data verified", plus the boot banner | Settles board identity for MAC `AC:27:6E:80:55:0C` (BB-LOG-001 O-2/O-3, BB-LOG-002 O-3) |
| O-2 | **Bring BB-BUP Rev A into `docs/procedures/`** as Markdown (currently a claude.ai artifact) | Step 4 |
| O-3 | **Bring the 01–06 templates into `docs/templates/`** | Step 4. Current location of the handover-pack templates to be confirmed |
| O-4 | BB-FW Rev C: correct Step 5 `%u` → `%lu`; add a `platform_packages` framework pin; absorb first-flash and first-C6 results | After O-1 |
| O-5 | Mark the claude.ai Doc "BB-FW Rev A" as superseded by the repo's Rev B | **Closed (Rev B):** banner added 2 Dec 2026 |
| O-6 | First C6 build: board ID present in platform 8.0.0; which USB port gives serial | BB-LOG-001 O-18 |
| O-7 | First recorded test: clean tree → tag `fw-v0.1.0` → build and flash → banner → BB-TST-002 in `records/BB-001/` | Needs O-1 and the BB-TST template (O-3) |
| O-8 | Carried from BB-LOG-001: UART debug path (O-7), DS18B20 on core 3.3.12 (O-8), USB cable on the tooling list (O-9), as-built config and MAC into the BOM and traveler (O-10), BB-BUP Rev B redlines (O-16) | |

---

## Revision history

| Rev | Date | Change | By |
|---|---|---|---|
| A | 02 Dec 2026 | Initial issue | AO |
| B | 02 Dec 2026 | Added the close-out section (filing commit `6d77ac2`, Rev A Doc superseded, handover revised and stored privately, Downloads cleared, new-chat decision); closed O-5; added lessons 5–6 | AO |
