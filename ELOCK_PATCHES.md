# eLock patches over upstream `nrfconnect/ncs-serial-modem`

This fork applies a small stack of eLock-specific patches on top of an
upstream baseline. The branch naming convention is
`elock-<upstream-version>`.

This file is the **source of truth** for what we have changed. Keep it
in sync with the actual commits — when you add a patch, append a row;
when you upstream a patch (or it lands in a future upstream baseline
that we then rebase to), remove the row.

## Baseline deviation: pinned to `main`, not a tag

The standing policy is to branch from upstream **release tags**. This
branch deviates deliberately: the PM→DTS partition work and the NCS 3.4
bump only exist on upstream `main`; there is no tagged release with DTS
partitions yet (the last tag, `v2.0.0-preview1`, still used Partition
Manager). We therefore pin to a specific upstream `main` commit for
reproducibility and cherry-pick forward from there.

- Upstream baseline: **`cb0f881`** (`nrfconnect/ncs-serial-modem` main)
- SDK: **NCS 3.4.0-rc1** (`nrf` `1c36e480`), Zephyr SDK 1.0.1
- Branch: **`elock-ncs34-dts`**

## Maintenance workflow

1. **Inter-baseline sync** = cherry-pick targeted upstream fixes; record
   each with a `cherry-pick from upstream <sha>` Origin entry.
2. **Baseline bump** = new branch from the new upstream commit/tag, then
   re-apply the eLock patch stack on top, resolving conflicts per patch.
   Update this file's baseline + inventory.
3. **Commit-prefix** so patches are easy to spot in `git log`:
   - `eLock: ...` — original eLock additions / upstream-file modifications
   - `app: ...` / `boards: ...` — eLock changes mirroring upstream prefixes
   - `cherry-pick from upstream <sha>: ...` — backports
4. **Isolate upstream-file modifications** into their own focused commit
   (new files we own never conflict on rebase; modified upstream files
   do — keep them auditable and trivially re-appliable).
5. **Upstream-fixable bugs** should be PR'd back upstream in parallel;
   drop our patch on the next sync once they land.

## Migration status

Re-applying the eLock stack onto the NCS 3.4 + DTS baseline is **in
progress**. Landed below; remaining work (app overlays cmux/ppp/full-
fota/carrier/elock adapted to DTS, AT+IFC sources, eLock signing key,
per-board no-b0 sysbuild) is tracked in the migration plan.

## Patch inventory (top of stack first)

| # | Commit | Files | Category | Why |
|---|--------|-------|----------|-----|
| 5 | `f13a3e5` | `app/src/sm_g7_indicator.c`<br>`app/src/sm_at_ifc.c`<br>`app/src/sm_at_extflash.c`<br>`app/src/sm_at_xslmver_alias.c`<br>`app/src/sm_uart_handler.{c,h}`<br>`app/Kconfig`<br>`app/CMakeLists.txt`<br>`app/boards/elock_g7_modem_nrf9160_ns.overlay`<br>`app/overlay-elock.conf` | eLock features | G7 functional set: SM_G7_INDICATOR, AT+IFC (+ `sm_uart_handler_reconfigure`), AT#XEXTFLASH, XSLMVER alias, customer overlay. Kconfig/CMakeLists additions kept in grouped blocks. Flash-trim stub mechanism (old f89b061) NOT carried — fits without it. TF-M minimal at ~97.7% of 0x7e00; the old SHA-384/512 drop is obsolete (NCS 3.4 minimal already excludes them) — headroom lever is bumping slot0_s to 0x10000 (needs HW FOTA re-validation). |
| 4 | `625dd82` | `app/src/sm_ctrl_pin.c` | **upstream-file mod / PR candidate** | Add the clock-control/onoff includes that `ext_xtal_control()` needs under `SM_EXTERNAL_XTAL` (upstream ships them missing because the default is off). Should be PR'd upstream. |
| 3 | `45dff19` | `app/sysbuild-elock.conf`<br>`app/secrets/.gitignore` | eLock sysbuild | No-b0 (`SECURE_BOOT_APPCORE=n`) + eLock signing key, via `-DSB_EXTRA_CONF_FILE=sysbuild-elock.conf` (upstream `sysbuild-softbank.conf` precedent). Upstream `sysbuild.conf` untouched. Signing key (`secrets/sign_key.pem`, gitignored) = same ECDSA P-256 as deployed g7_modem (fingerprint verified) → FOTA validates on old bootloader. |
| 2 | `d16373e` | `zephyr/module.yml` | eLock — **upstream-file mod** | Add `board_root: .` so Zephyr discovers the out-of-tree `boards/elock/g7_modem/`. Only upstream-maintained file we modify in the board stack — **watch for conflicts on baseline bump.** |
| 1 | `6774321` | `boards/elock/g7_modem/*`<br>`app/boards/elock_g7_modem_nrf9160_ns.overlay`<br>`app/sysbuild/mcuboot/boards/elock_g7_modem_nrf9160.conf` | eLock board support (DTS) | nRF9160 board on the DTS-partition baseline. Includes `nordic/nrf91xx_partition.dtsi` for the standard layout, app overlay narrows slot secure/NS split and defines modem IPC SRAM nodes, no b0 (MCUboot@0x0). Flash boundaries (slot0@0x10000, slot1@0x80000) kept bit-identical for FOTA compat with deployed 1.1.6/2.0.0. All new files we own. |

### Superseded from the previous baseline (`elock-2.0.0` over `v2.0.0-preview1`)

The PM-era stack is folded into the DTS port, not cherry-picked verbatim:

| Old commit | Disposition |
|---|---|
| `db89885` initial fork (board + custom AT cmds + `pm_static`) | board part → `6774321` (now DTS); custom AT cmds (`sm_g7_indicator.c`, `sm_at_extflash.c`, …) **pending re-apply**; `pm_static` **dropped** (DTS). |
| `6a62b9f` AT+IFC + 3GPP factory default | 3GPP default (uart0 115200) → folded into `6774321` board common.dts; AT+IFC sources **pending re-apply**. |
| `3c5d337` NCS 3.3 board schema | obsolete — board.yml `full_name` + `nrf9160_ns_sica.dtsi` already current on this baseline. |
| `f89b061` build-trim stub infra | **pending** — likely unneeded (app fits at 62% flash without trimming); revisit in Phase D. |
| `d76209c` trim-to-fit repartition | **dropped** — DTS layout fits; partitioning now in DTS. |
| `819d449` discard RX before workq | **dropped** — upstream `d58181d` is in the `cb0f881` baseline. |
