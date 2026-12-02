# Session logs — index

Session logs record what was done at the bench and workstation, what was decided and why, and what remains open. They are records: once issued, a revision is never edited. Corrections are made by issuing the next revision and logging the change in its revision history.

| Doc ID | Rev | Title | Period | Workstation | File |
|---|---|---|---|---|---|
| BB-LOG-001 | C | Firmware repo & Linux workstation bring-up | 2026-10-18 – 2026-12-01 | StickerMutt | `BB-LOG-001_firmware-bringup.md` |
| BB-LOG-002 | A | GitHub/SSH setup, serial access, repo publication | 2026-11-11 – 2026-12-01 | StickerMutt | `BB-LOG-002_github-ssh-repo-setup.md` |
| BB-LOG-003 | A | BB-FW Rev B filing and repo migration | 2026-12-02 | StickerMutt | `BB-LOG-003_rev-b-migration.md` |

## Reading order

The two logs overlap in time. Read them in this order:

1. BB-LOG-001 Sessions 1–4: plan, OS, firmware update, cable
2. BB-LOG-002 Sessions 1–3: SSH key, agent, udev rules and `dialout`
3. BB-LOG-001 Sessions 5–6: board detected, versions pinned, first build; then local commit `d0194ba`
4. BB-LOG-002 Session 4: GitHub repo created; `d0194ba` merged with `c87ad94` into `1bed596` and pushed
5. BB-LOG-001 Session 7: reconciliation, decisions P-1 to P-5, BB-FW Rev B issued
6. BB-LOG-003: BB-FW Rev B filed (`99c1a17`); repo migrated to the Rev B layout (`c0108ff`)

## Conventions

- File name: `BB-LOG-NNN_short-topic.md`. Numbers are never reused.
- `[unconfirmed]` means instructed or stated, but no confirming output was recorded.
- Open items cross-reference each other by log and number (e.g. "BB-LOG-002 O-3").
