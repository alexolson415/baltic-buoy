# BB-LOG-002 — Session Log: GitHub/SSH Setup, Serial Access, Repo Publication

| Field | Value |
|---|---|
| Doc ID | BB-LOG-002 *(provisional: confirm against the firmware-setup chat's log numbering at merge)* |
| Rev | A |
| Period | 2026-11-11 to 2026-12-01 |
| Operator | A. Olson |
| Workstation | StickerMutt (Ubuntu desktop, GNOME; git 2.43.0; Secure Boot enabled) |
| Related docs | BB-FW Rev A (Firmware Repo Setup Guide), BB-BUP Rev A, 00-HANDOVER |
| Scope | Prerequisites for BB-FW: git identity, GitHub SSH authentication, SSH agent, `gh` CLI, Linux serial access, and publication of the existing local repo to GitHub |

**Marker convention:** `[unconfirmed]` means the step was instructed or stated, but no command output confirming it was recorded in this session.

---

## Session 1 — 2026-11-11: GitHub SSH authentication

### Done
- Checked baseline: `mokutil --sb-state` returned `SecureBoot enabled`; `git version 2.43.0`; global `user.name=alexolson415`, `user.email=alexolson415@gmail.com`.
- Inventoried `~/.ssh`: existing ed25519 key pair dated 2026-10-18; no `known_hosts`; no `config`.
- First `ssh -T git@github.com`: verified GitHub host key fingerprint `SHA256:+DiY3wvvV6TuJJhbpZisF/zLDA0zPMSvHdkr4UvCOqU` against GitHub's published value and accepted it, which created `known_hosts`.
- Retired the old key (`SHA256:uQUwiCbo…`) by moving it to `id_ed25519.old`, then generated a new ed25519 key (`SHA256:WkrjrViR+BVv2OwyGZk4Yld1uIdy39WzmyEVlGv3nPY`, comment `alexolson415@StickerMutt`) with a passphrase.
- Added the new public key to GitHub (Authentication type), titled by machine and date.
- Started a temporary OpenSSH agent (`eval "$(ssh-agent -s)"`), loaded the key, and confirmed `Hi alexolson415! You've successfully authenticated`.
- Diagnosed the agent socket: `SSH_AUTH_SOCK=/run/user/1000/keyring/ssh` (stale), while `gcr-ssh-agent.service` was active and listening on `/run/user/1000/gcr/ssh`.
- Tested `export SSH_AUTH_SOCK=/run/user/1000/gcr/ssh`: the key was listed, and `ssh -T` succeeded.
- Created `~/.config/environment.d/10-ssh-auth-sock.conf` (confirmed present 2026-11-16).
- Deleted the old key from GitHub's SSH key list. `[unconfirmed]`
- Deleted the local `id_ed25519.old` and `.old.pub` files. `[unconfirmed]`

### Decisions
- **Replace the key rather than keep guessing the passphrase.** A lost passphrase can't be recovered, and a new key costs about 2 minutes.
- **One key per machine, with the title naming machine and date.** This allows revoking a single device without affecting others. It's standard practice.
- **Keep a passphrase on the key.** It protects the key if the disk or files are copied.
- **Use the GNOME gcr agent rather than fight the crashed gnome-keyring agent.** gcr was healthy; only the socket path was wrong.

### Issues
| # | Symptom | Root cause | Resolution |
|---|---|---|---|
| 1.1 | `ssh-add -1` returned "unknown option" | Typo: digit 1 instead of lowercase L | Re-ran as `ssh-add -l` |
| 1.2 | `sign_and_send_pubkey: … agent refused operation`, then `Permission denied (publickey)` | The key's passphrase was forgotten. The prompt asked for the *key* passphrase, not the login password | Key replaced (see Done) |
| 1.3 | "Bad passphrase" ×4 | Same as 1.2 | Same |
| 1.4 | Pasted the fingerprint instead of the public key into GitHub | The fingerprint line printed by `ssh-keygen` looks key-like | Pasted the full `ssh-ed25519 …` line from `cat ~/.ssh/id_ed25519.pub` |
| 1.5 | "SSH Key Agent has closed unexpectedly" crash dialog | The gnome-keyring SSH component crashed | Dismissed (Don't send, Relaunch). The relaunch did not restore the agent |
| 1.6 | `ssh_dispatch_run_fatal: Broken pipe` | The connection idled while the passphrase prompt waited | Load the key into an agent before connecting |
| 1.7 | `Error connecting to agent: Connection refused`, persisting after `systemctl --user restart gcr-ssh-agent.*` | `SSH_AUTH_SOCK` pointed at the dead gnome-keyring socket, not gcr's | Interim: temporary OpenSSH agent. Root cause found by comparing socket paths |

---

## Session 2 — 2026-11-16: Agent fix, `gh`, commit identity, platform decisions

### Done
- `gh auth status`: logged in as `alexolson415` (keyring), git protocol **ssh**, scopes `admin:public_key, gist, read:org, repo`. No change needed.
- After logout and login, `SSH_AUTH_SOCK` was still `/run/user/1000/keyring/ssh`. Diagnosis: the `environment.d` file existed, but `~/.config/autostart/` was empty, so the gnome-keyring SSH autostart was still running.
- Created the autostart override `~/.config/autostart/gnome-keyring-ssh.desktop` with `Hidden=true`. `[unconfirmed: file contents not shown; effect inferred from the next output]`
- After the next login, `SSH_AUTH_SOCK=/run/user/1000/gnupg/S.gpg-agent.ssh`: gpg-agent had taken the slot.
- Confirmed `ssh -T` worked through gpg-agent's fallback (passphrase prompt each time).
- Appended a gcr pin to `~/.bashrc` (confirmed with `tail -5`):
  ```bash
  if [ -S "$XDG_RUNTIME_DIR/gcr/ssh" ]; then
    export SSH_AUTH_SOCK="$XDG_RUNTIME_DIR/gcr/ssh"
  fi
  ```
- Confirmed `/run/user/1000/gcr/ssh` exists and `gcr-ssh-agent.socket` is `active`.
- Loaded the key with `ssh-add` and confirmed `ssh -T git@github.com` → `Hi alexolson415!` with no prompt.
- Rotated the key passphrase with `ssh-keygen -p -f ~/.ssh/id_ed25519` after accidental exposure. `[unconfirmed: stated by operator, no output recorded]`
- Set the commit email to the GitHub noreply address `<id>+alexolson415@users.noreply.github.com`, replacing a literal `<id>` placeholder that had been set by mistake. `[unconfirmed: operator reported "all done"; the final value was not shown]`
- Enabled GitHub "Keep my email addresses private" / "Block command line pushes that expose my email". `[unconfirmed]`
- Located the firmware setup guide (BB-FW Rev A, Claude Doc dated 2026-11-03) and reconciled it with the plan.

### Decisions
- **Pin terminals to gcr through `.bashrc`** rather than accept gpg-agent. gcr is a single agent already verified with this key, it caches for the whole login, and the shell pin can't be overridden at login. *Limitation:* GUI-launched apps (e.g. VS Code from the dock) still see gpg-agent; address that only if it comes up.
- **Keep `gh` on the SSH protocol.** That gives one authentication path for git operations. The missing `workflow` scope only matters for HTTPS token pushes.
- **Use the noreply commit email.** The repo is a public portfolio, and an email address in commit history is permanent.
- **StickerMutt is the primary project machine; the OMEN 16 is a cold standby with its own SSH key, not a VM clone.** A VM on the OMEN would reintroduce single-point dependence and add USB-passthrough fragility at the hardware-debug layer. Redundancy comes from GitHub plus pinned `platformio.ini`.
- **USB-A to USB-C data cable for flashing.** StickerMutt has only USB-A ports, and cheap USB-C boards often lack the CC resistors that C-to-C connections need.
- **Follow BB-FW for board roles:** XIAO ESP32-C3 = node, ESP32-C6 = base, both on pioarduino (Arduino core 3.x). This supersedes advice given earlier in the session to use the C3 only.
- **Stay on Arduino under PlatformIO for v0.1** (per 00-HANDOVER), with sensor logic behind a thin HAL. Zephyr is deferred to the STM32 follow-on.
- **Public-repo boundary:** firmware and BB-* records only. Handovers (career, COI, VAT, sourcing) stay private.

### Issues
| # | Symptom | Root cause | Resolution |
|---|---|---|---|
| 2.1 | Socket still `keyring/ssh` after logout | Autostart override never created; `environment.d` alone is overridden by gnome-keyring at login | Created the `Hidden=true` override |
| 2.2 | Socket became `gnupg/S.gpg-agent.ssh` | gpg-agent's session hook runs after `environment.d` | `.bashrc` pin to gcr |
| 2.3 | First `.bashrc` check showed no snippet | The append command hadn't been run | Re-ran it and confirmed with `tail` |
| 2.4 | `ssh -T` hung, and the typed passphrase echoed to the terminal and was pasted into chat | gcr prompts through a GUI dialog that was hidden; `ssh` waited silently | Passphrase rotated. Use `ssh-add` in the terminal to avoid the GUI prompt |
| 2.5 | "Emails" not found in GitHub settings | Was in repository settings, not account settings | Account settings → Access → Emails (github.com/settings/emails) |
| 2.6 | `user.email` set to the literal `<id>+…` | The example placeholder was copied | Overwritten with the real address `[unconfirmed]` |

---

## Session 3 — 2026-11-19: Linux serial access

### Done
- Installed the PlatformIO udev rules to `/etc/udev/rules.d/99-platformio-udev.rules`. The `tee` echo showed the full file, including the Espressif `303a:1001` / `303a:4001` entries.
- Reloaded the rules (`udevadm control --reload-rules && udevadm trigger`). `[unconfirmed]`
- Added the user to the `dialout` group and confirmed after re-login with `groups`. `[unconfirmed: operator reported "Looks good"; no output shown]`

### Decisions
- **Install PlatformIO udev rules rather than rely on `dialout` alone.** The rules cover both boards' native USB (`303a:1001`) and the common UART bridges (CP210x, CH34x).

### Issues
- None.

---

## Session 4 — 2026-12-01: Board detection, GitHub repo, local repo merge

### Done
- `pio device list` showed `/dev/ttyACM0`, `VID:PID=303A:1001`, `SER=AC:27:6E:80:55:0C`, "USB JTAG/serial debug unit". The data cable and udev rules are working.
  - Which board this is (C3 or C6) was not recorded. `[unconfirmed]`
- Created the GitHub repo `alexolson415/baltic-buoy` with a LICENSE (21 lines; license type not recorded `[unconfirmed]`).
- `git ls-remote` hung. `ssh-add -l` listed the key, but it was locked behind a hidden GUI prompt. Unlocked it with `ssh-add` in the terminal, after which `ssh -T` succeeded and `ls-remote` returned `c87ad94 refs/heads/main`, `exit: 0`.
- Cloned into `~/baltic-buoy` (wrong location; it contained only `LICENSE`).
- Discovered the existing local repo `~/projects/baltic-buoy`: branch `main`, clean tree, commit `d0194ba` "BB-FW: PlatformIO skeleton for XIAO ESP32-C3, pinned platform and lib_deps", no remote, with a prior successful build (`.pio/build/xiao_c3/firmware.bin`).
- Reviewed the tracked files before publishing (`git ls-files`): `firmware/{.gitignore, firmware_components, include/README, lib/README, platformio.ini, scripts/fw_version.py, src/main.cpp, test/README}`. No secrets and no build output.
- Recorded the contents of `firmware_components`: espressif32 8.0.0; Arduino core 3.3.12 (framework-arduinoespressif32 @ 4.30312.261116); toolchain-riscv32-esp 14.2.0+20260121; esptool 5.4.0; RadioLib 7.7.1, OneWire 2.3.8, DallasTemperature 4.0.6, TinyGPSPlus 1.1.0.
- Added `origin`, fetched, and merged `origin/main` with `--allow-unrelated-histories` → merge commit `1bed596`. Pushed with `git push -u origin main` (`c87ad94..1bed596`). `main` now tracks `origin/main`.
- Verified on the GitHub web page. `[unconfirmed]`
- Removed the redundant clone `~/baltic-buoy`. `[unconfirmed]`

### Decisions
- **Keep the existing local repo and merge GitHub's commit into it,** rather than copying files into the fresh clone. This preserves the date and message of `d0194ba` as traceability evidence.
- **Canonical working copy is `~/projects/baltic-buoy`.**
- **The git repo is the single source of truth for BB-XX documents** (`docs/procedures`, `docs/templates`, `records/BB-00N/`). Claude Project holds reference copies plus the private handovers. Claude Docs are for drafting only; a document is released when it is committed. The layout is not yet created.

### Issues
| # | Symptom | Root cause | Resolution |
|---|---|---|---|
| 4.1 | `git ls-remote` produced no output (hang) | Key listed by gcr but locked; the GUI unlock prompt was hidden | `ssh-add ~/.ssh/id_ed25519` in the terminal |
| 4.2 | Two `baltic-buoy` folders | The instructed `cd ~ && git clone` cloned into home while an existing repo already lived in `~/projects` | Merged GitHub history into the existing repo; clone removed `[unconfirmed]` |
| 4.3 | BB-FW Step 1 (`git init` + `remote add`) conflicts with a GitHub repo created with a LICENSE | Guide assumes an empty remote | Used fetch + merge `--allow-unrelated-histories`. Guide needs revision |

---

## Lessons learned
1. **An SSH key passphrase is a separate secret from the login password and can't be recovered.** Store it in a password manager *before* confirming it at `ssh-keygen`.
2. **Ubuntu GNOME can run three competing SSH agents** (gnome-keyring, gcr, gpg-agent). Which one owns `SSH_AUTH_SOCK` depends on login order, and `environment.d` loses to later session hooks. A shell-level pin is the override you control.
3. **gcr lists keys in `~/.ssh` even while they're locked.** "Key listed" ≠ "key usable". A hang with no prompt means a hidden GUI dialog. Run `ssh-add` once per login.
4. **Never type a secret into a prompt you can't see.** Text typed into a hung terminal echoes in plain text.
5. **Check for existing local work before cloning.** `ls ~/projects` would have shown the existing repo before a second copy was made.
6. **Review `git ls-files` before the first push to a public remote.** Pushing is effectively irreversible for anything sensitive.
7. **Placeholders in instructions get copied literally.** Prefer commands that compute the value (e.g. `gh api user --jq …`) over hand-substitution.
8. **Data-capable cable plus udev rules** are the two prerequisites for serial on Linux. `303A:1001` on `/dev/ttyACM0` confirms both.

## Open items
| # | Item | Owner | Notes |
|---|---|---|---|
| O-1 | Confirm the final `git config --global user.email` value and the GitHub email-privacy settings | AO | Session 2 `[unconfirmed]` |
| O-2 | Confirm `~/baltic-buoy` removed and GitHub shows `firmware/` + `LICENSE` | AO | Session 4 `[unconfirmed]` |
| O-3 | Identify which board has MAC `AC:27:6E:80:55:0C`; record it for the BB-BUP Step 2 cross-check | AO | |
| O-4 | Align the environment name: repo `xiao_c3` vs BB-FW `node-bringup-esp32` | AO | Before tagging `bb-tst-002-r1` |
| O-5 | `.gitignore` location: repo has `firmware/.gitignore`; BB-FW specifies the repo root | AO | |
| O-6 | Replace or supplement the hand-written `firmware_components` with generated `DEPENDENCIES.txt` (`pio pkg list`) | AO | |
| O-7 | Confirm the `platform =` line is a pinned pioarduino release URL, not the registry `espressif32` | AO | `firmware_components` says "espressif32 8.0.0" |
| O-8 | Create the `docs/` + `records/` layout; migrate BB-FW, BB-BUP and templates as Markdown; add `README.md` | AO | Handovers stay out |
| O-9 | Revise BB-FW to Rev A.1: tick the git/GitHub prerequisites; add Linux serial setup (udev + `dialout`); replace Step 1 `init` with clone or fetch-merge | AO | |
| O-10 | Optional: enable GNOME "unlock automatically on login" for the SSH key, or keep `ssh-add` per login | AO | Trade-off: any logged-in session can push |
| O-11 | If GUI-launched tools need the agent, fix `SSH_AUTH_SOCK` session-wide (gpg-agent ssh hook) | AO | Only if needed |
| O-12 | Confirm the license type in `LICENSE` | AO | BB-FW suggests MIT or Apache-2.0 for firmware |

## Revision history
| Rev | Date | Change | By |
|---|---|---|---|
| A | 2026-12-01 | Initial release, covering 2026-11-11 to 2026-12-01 | A. Olson |
