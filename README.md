# kernel_xiaomi_mt6895-6.12

> **Latest Breakthrough (December 2026):** Integrated the full `5.10`-userspace/firmware compatibility layer for Linux 6.12 (ported from [`BkaNeko/xaga-6.12-kernel`](https://github.com/BkaNeko/xaga-6.12-kernel)): replaced `mali-valhall` (`r32p1`) with OPPO's MT6895 `mali-r54` (`r54p1-11eac0`, UK `1.38`), added the `5.10` GPUEB IPI bridge, GED OPP defer + utilization exports, `5.10` HWC `0xc0806445` layering translation, `0x0a..` DRM plane modifiers & OVL alpha blend preservation, MML PQ HAL translation, `dsi0` `MT6895_POWER_DOMAIN_DISP` + DSI/RDMA IRQ quiesce + LK FB post-IOMMU unwind, NXP NFC/eSE (`nxp_i2c.ko` + `p73.ko`), and `mediatek-cpufreq-hw.ko` (`policy0/4/7`).
> **Real Device Baseline (Run 105 - November 2026):** Linux 6.12 GKI kernel booted into Android 16 userspace on POCO X4 GT / Redmi K50i (`xaga` / `xagain`, Dimensity 8100), decrypting FBE `/data` via Microtrust Beanpod TEE 520 (`isee.ko`) before stalling on the old `r32p1` GPU MMU shareability fault and `5.10` HWC/GPUEB ABI mismatches.
> **DVFSRC & Packaging Verification:** `mtk-dvfsrc-start.ko`, `vrt-check.py` (VRT header v4 + legacy LZ4 checks), [`check_syms.py`](scripts/check_syms.py), `select-modules.py`, `audit-modules.py`, `check-dtb.sh`, and XAGR early LK ring buffer patches ([`docs/lk-log-patches/`](docs/lk-log-patches/)).

---

## Current Condition

Targeting Android 16 / MIUI / HyperOS stock vendor partitions on **POCO X4 GT / Redmi K50i / Redmi Note 11T Pro (`xaga`, MediaTek Dimensity 8100 / `MT6895`)** with Linux **6.12 GKI**:

### 🟢 Implemented & Verified in Build / Host Tests
- **Arm Mali-G610 MC6 (`mali-r54`, `r54p1-11eac0`, UK `1.38`):** Replaced the `r32p1-01eac0` (`mali-valhall`) stack (which triggered `GPU_SHAREABILITY_FAULT 0x88` under RenderEngine load) with OPPO MT6895 `mali-r54` (`mali_kbase.ko`, `mali_mgm.ko`, `mali_prot_alloc.ko`) matching stock userspace `libGLES_mali.so` and `mali_csffw.bin`, plus tolerance when the optional GPU QoS DT node is absent.
- **5.10 GPUEB Bridge & GED Deferral:** Added `gpufreq_xaga_legacy.c` (`5.10 <-> 6.12` IPI command/limiter/shmem translation, local spinlock IRQ flags) gated on root DT `xaga,dt-ver`, gated `/proc/ged` creation in `ged_main.c` behind usable OPP counts (`-EPROBE_DEFER`), and exported `ged_dvfs_get_util_{active,3d,ta,comp}` in `ged_dvfs.c`.
- **5.10 HWC, DRM Plane Modifiers, OVL Blend & MML PQ:**
  - Intercepted legacy HWC `DRM_MTK_LAYERING_RULE` (`0xc0806445`, `128`-byte header / `60`-byte layers) in `mtk_drm_drv.c` + `mtk_layering_rule_base.c`.
  - Declared `0x0a..` private buffer modifiers in `mtk_drm_plane.c` and decoded `0x0a` alpha flags (`PREMULTI` / `COVERAGE` before `CONST_BLD`) via `mtk_fb_get_modifier()` in `mtk_disp_ovl.c`.
  - Added legacy MML PQ ioctl translation (`0xc1d05700/01`, `0xc1c05702/03`) in `mtk-mml-pq-core.c`.
- **Display Power Domains, IRQs & LK FB Timing:** Attached `MT6895_POWER_DOMAIN_DISP` to `dsi0` in `mt6895.dts`, added synchronous `DSI`/`RDMA` IRQ quiesce across poweroff/unprepare, and added post-IOMMU attach error unwind in `mtk_drm_gem.c` / `mtk_drm_crtc.c`.
- **eSE / NFC Hang Prevention (`nxp_i2c.ko` + `p73.ko`):** Added NXP `nxp-i2c` + `p73-spi` drivers matching `cust_mt6895_nfc_nxp.dtsi` (`qcom,nq-nci` + `nxp,p61`) with DT-compatible lookup in `p73_dev_open()` so Microtrust `vendor.secure_element` does not hang in `TEE_IOC_INVOKE` before lockscreen.
- **CPUFreq & Clock/USB/Storage Parity:** Enabled `mediatek-cpufreq-hw.ko` (`policy0/4/7` DVFS), `clk-fhctl-mcupm.c` / `clk-fhctl.c` probe deferral guards, `xhci-mtk-hcd-v2` before `mtu3` ordering, `NVT36672C` touch + `xiaomi_touch`, `goodix_cap` fingerprint, `mt6375` PMIC/charger/gauge, and Microtrust TEE 520 (`isee.ko`).

### 🟡 Pending On-Device Validation
- **Next Device Flash Test:** Validate full Android boot through `boot_completed=1` and lockscreen UI/touch with the new `mali-r54` + HWC/MML/GPUEB + `nxp_i2c`/`p73` + `mediatek-cpufreq-hw` images.
- **Disabled / Later-Phase Subsystems:** `adsp/` and `audio_ipi/` remain commented out in `drivers/misc/mediatek/Makefile` (audio DSP & camera ISP/connectivity bringup follow after lockscreen verification). Note `audio_ipi_dma.c` still needs queue-ready guards before re-enabling `audio_ipi.ko`.

---

## Overview

**Android 6.12 Out-of-Tree Kernel Modules Port Tree** for `xaga` (Redmi Note 11T Pro / POCO X4 GT / Redmi K50i, MediaTek Dimensity 8100 / `MT6895`):

- **Base Tree:** OPPO 6.12 MediaTek module tree (`kernel_device_modules-6.12`, Kleaf/mgk build model)
- **Porting Source:** Xiaomi 5.10 ESK kernel (`../baselines/kernel/kernel_xiaomi_mt6895`, `16.2-rebase`) & official 5.10 kernel (`xaga-s-oss`)
- **Kernel Version:** Linux 6.12 (GKI Common + MTK mgk rules)
- **Paired Kernel Source:** OPPO 6.12 Kernel Base (`../android_kernel_oddo_mt6895`, version 6.12.23)

---

## Directory Structure

- `kernel_device_modules-6.12/` — Main module tree (Kleaf/BUILD.bazel + Kbuild dual build paths)
- `scripts/` — Tooling suite: `vrt-check.py` (VRT validation), `select-modules.py` (symbol closure), `audit-modules.py` (gap audit), `gen-modules-load.py` (topological load order), `check-dtb.sh` (DTBO fixup validation), `live_logger.py`
- `docs/lk-log-patches/` — Complete XAGR ring buffer patches for early-boot LK log persistence
- `STATUS.md` — Porting status overview (progress, build steps, known gaps, next steps)
- `BRINGUP.md` — Bring-up guide (build recipes, power-on sequences, charging/display/touch alignment)
- `xaga-drm-restore.md` — MTK DRM dependency chain recovery guide
- `xaga-log-capture.md` — Log capture methods (XAGR ring buffer, expdb dumping, panic debugging)
- `README.md` — This file (repository overview, ported components, known gaps)

---

## Upstream References

Portions of this codebase originate from the following public repositories:

- **[XagaForge/android_kernel_xiaomi_mt6895](https://github.com/XagaForge/android_kernel_xiaomi_mt6895)** (Community GKI 5.10 kernel for xaga) — Source for board DTS and Xiaomi drivers (`panel-l16`, touch, charger, haptics OOT drivers).
- **[ramabondanp/alps-kernel_device_modules-6.12](https://github.com/ramabondanp/alps-kernel_device_modules-6.12)** (MTK ALPS 6.12 OOT module tree) — Reference for MTK platform modules, DRM dependency chains, and `BUILD.bazel`/`mgk_64.bzl` mappings.

Other base sources: OPPO 6.12 kernel and module trees (`android_kernel_oddo_mt6895`), official Xiaomi 5.10 kernel base, and LineageOS xaga source.

---

## Building

This tree can be built locally using `./build.sh` or automatically in the cloud via **GitHub Actions** (`.github/workflows/ci-build.yml`).

### One-Click Build & Packaging: `./build.sh`

In a complete workspace containing the paired kernel (`../android_kernel_oddo_mt6895`), `build.sh` executes the full compile and packaging flow:

1. **Config:** `gki_defconfig` + `mgk_64_k612_defconfig` + `vendor/xaga.config`
2. **Kernel Image:** `Image` + `Image.gz` (gzip)
3. **In-tree Modules:** Generates/refreshes `Module.symvers`
4. **Out-of-Tree Modules:** Compiles **200+ `.ko` modules** (`make M=`)
5. **DTS Compilation:** `mt6895.dtb` (SoC base) + `xaga.dtbo` / `xaga_global.dtbo` (verified via `fdtoverlay`)
6. **Images Packed:**
   - `images/out/boot_new.img` — `magiskboot -n`: `Image.gz` kernel + KernelSU
   - `images/out/vendor_boot_new.img` — `mkbootimg`: official vendor ramdisk populated with 6.12 `.ko` modules (stripped via `llvm-strip --strip-debug` to ~25MB) + rebuilt `modules.load`/`modules.dep`
   - `images/out/dtbo_new.img` — DTOv1 format

```bash
./build.sh                        # Default: Full compilation + packaging (outputs to images/out/)
./build.sh --modules-only         # Compile kernel modules only (200+ .ko files), no boot packaging
./build.sh --no-clean             # Incremental compilation (does not clean previous objects)
./build.sh --skip=BOOT,VENDOR     # Compile but skip specific image packaging steps
./build.sh --help
```

### Environment Overrides:
- `K`: Path to base 6.12 kernel tree (`android_kernel_oddo_mt6895`)
- `M`: Path to modules tree (`./kernel_device_modules-6.12`)
- `LLVM_PREFIX`: Path to AOSP Clang toolchain (e.g., `$HOME/clang`, **AOSP clang-r536225** recommended)
- `JOBS`: Number of parallel compile jobs (defaults to `nproc`)

---

## Ported Components (from 5.10 Baselines)

All drivers are registered in Kleaf's `kernel/kleaf/mgk_64.bzl` and `BUILD.bazel`:

| Module | Description |
|---|---|
| **goodix_cap** | Goodix GF3626ZS9 capacitive fingerprint driver (ported to Linux 6.12 SPI APIs) |
| **simtray** | SIM tray status detection |
| **hwid** | `/sys/hwid` hardware board identification |
| **xiaomi_touch + double_click** | Xiaomi touch framework + double-tap-to-wake |
| **NVT36672C** | Novatek SPI touchscreen (adapted for Linux 6.12) |
| **aw8697 haptic** | Awinic linear haptic motor |
| **leds-ktz8863a + panel-l16 (x2)** | Backlight controller + dual L16 DSC display panels with ESD recovery |
| **ln8000 / sc8551 / sc8561 / bq28z610** | Dual charge pump ICs + battery fuel gauge (`bms` power supply) |
| **pd_cp_manager + Charging Framework** | Complete `mtk_charger`/`mtk_pd_*` suite (`mtk-master-charger` alignment) |
| **6x Camera Sensors** | `s5khm2`, `s5k4h7`, `ov16a1`, `s5kgw1`, `gc02m1`, `ov02b10` (`src-v4l2`) |
| **KTD2687 Flashlight** | Dual-LED camera flash driver + core flashlight subsystem wiring |
| **MTK Pump Express** | `pep`/`pep20`/`pep40`/`pep45`/`pep50`/`pep50p` fast charging protocols |
| **MTK Platform Modules (123 ko)** | Complete platform module suite synchronized from ALPS tree |
| **MTK DRM Subsystem (60+ modules)** | `mediatek_v2` (80+ files), `mml`, `gpufreq v2`, `slbc`, `system_heap`, `mmdvfs`, `vmm` (0 undefined symbols) |
| **Microtrust Beanpod TEE 520 (`isee`)** | Beanpod KeyMint & Userdata Decryption driver ported to Linux 6.12 GKI |
| **NXP NFC & eSE (`nxp_i2c.ko`, `p73.ko`)** | NXP NCI I2C + P73 SPI secure element drivers with DT-compatible lookup preventing `vendor.secure_element` TEE hang |
| **CPUFreq HW (`mediatek-cpufreq-hw.ko`)** | Hardware `policy0/4/7` CPU frequency scaling driver (`450MHz..2.85GHz`) |
| **Mali Valhall GPU (`mali_kbase`, `mali_prot_alloc`, `mali_mgm`)** | OPPO MT6895 Mali-G610 MC6 `mali-r54` (`r54p1-11eac0`, UK `1.38`) driver matching stock `libGLES_mali.so` + `mali_csffw.bin`, replacing the `r32p1` port |

### Mali Valhall CSF GPU Driver Architecture (`mali-r54` / Linux 6.12 GKI)
- **DDK & ABI Parity:** Uses OPPO Android 16 / Linux 6.12 `r54p1-11eac0` (`UK 1.38`) `mali_kbase.ko` with `mali_mgm.ko` and `mali_prot_alloc.ko`, matching the stock userspace Vulkan/GLES blob and CSF firmware while tolerating the missing optional GPU QoS record node.
- **5.10 GPUEB Bridge & GED Coordination:** [`gpufreq_xaga_legacy.c`](kernel_device_modules-6.12/drivers/gpu/mediatek/gpufreq/v2/gpufreq_xaga_legacy.c) translates `6.12` GPUFREQ IPI commands, limiter IDs, and split `0x400` shmem layout to xaga's signed `5.10` GPUEB firmware; `ged.ko` defers `/proc/ged` until OPPs are populated and exports `ged_dvfs_get_util_*`.
- **Allocation & Dependency Order:** Automated `modules.dep` sequencing ensures `mali_prot_alloc.ko`, `mali_mgm.ko`, `ged.ko`, `clk-mt6895-mfgcfg.ko`, and `fhctl.ko` initialize before `mali_kbase.ko` to expose `/dev/mali0`.

---

## Hardware ⟷ Kernel Driver ⟷ Firmware Map (Dimensity 8100 / MT6895)

On MediaTek platforms, the GPU does not operate in isolation—it is part of a tightly coupled co-processor ecosystem managed via firmware mailboxes, interconnect QoS, and real-time power arbiters.

| Hardware Block | Physical Hardware Role | Kernel Modules / Drivers | Firmware / Interface |
| :--- | :--- | :--- | :--- |
| **Arm Mali-G610 MC6** | GPU 3D rendering, compute engines, job queues, shader cores | `mali_kbase.ko`<br>`mali_mgm.ko`<br>`mali_prot_alloc.ko` | Direct MMIO registers + IRQ lines + `mali_csffw.bin` |
| **SSPM** *(Smart System Power Manager)* | Dedicated **Cortex-M4** hardware co-processor managing real-time low-power states, DRAM bandwidth limits, and GPU frequency bounding | `tinysys-scmi.ko`<br>`sspm_v3.ko`<br>`mtk_tinysys_ipi.ko` | **`sspm.img`**<br>Communicates via ARM SCMI mailbox and shared SYSRAM buffer |
| **GPUEB** *(GPU Event Bus)* | Hardware performance counter bus monitoring GPU frame execution time, load bursts, and thermal output | `mtk_gpueb.ko`<br>`gpufreq_xaga_legacy.c`<br>`ged.ko` | Stock `5.10` GPUEB firmware via `5.10 <-> 6.12` IPI/shmem bridge |
| **DVFSRC & MT6315 PMIC** | Hardware Dynamic Voltage/Frequency Scaling Resource Collector + Buck Regulator for `V_GPU` power rails | `mtk-dvfsrc*.ko`<br>`mtk_gpufreq_mt6895.ko`<br>`mtk_gpu_hal.ko` | Controls `VGPU_DVFS` and `VGPU_SRAM` power domains |
| **EMI / SMI** *(Ext. Memory Interface & Smart Multimedia Interface)* | LPDDR5 memory controller, QoS bus arbitration, memory bandwidth throttling | `mtk_qos.ko`<br>`mtk_gpu_qos.ko`<br>`gpu_bm.c` | Shares bandwidth tables with SSPM over SCMI (`qos_ipi_to_sspm_scmi_command`) |
| **MTK IOMMU & EMI MPU** | Address translation (MMU-500) and hardware memory firewall protecting GPU buffers and DRM secure memory | `mtk_iommu.ko`<br>`emimpu.ko`<br>`system_heap.ko` | Hardware Translation Lookaside Buffers (TLB) |
| **Gas Engine / Orchestration** | MediaTek proprietary user-space $\leftrightarrow$ kernel arbitration layer (FPSGO, frame fence sync, thermal back-off) | `ged.ko` | `/dev/ged` interface exposed to Android `SurfaceFlinger` and `libGLES_mali.so` |

### Deterministic Initialization Sequence

```mermaid
graph TD
    A["1. Hardware Mailbox & Clocks (tinysys-scmi.ko)"] --> B["2. SSPM / GPUEB Legacy Bridge (mtk_gpueb.ko, gpufreq_v2)"]
    B --> C["3. Memory & Clock Deps (mali_prot_alloc.ko, mali_mgm.ko, fhctl.ko)"]
    C --> D["4. MediaTek Gas Engine Driver (ged.ko, waits for GPUEB OPPs)"]
    D --> E["5. Arm Mali GPU Driver (mali_kbase.ko, r54p1-11eac0)"]
    E --> F["6. /dev/mali0 created -> HWC & SurfaceFlinger Composition"]
```

---

## Project Status

### ✅ Completed

| Item | Details |
|------|---------|
| **227+ Kernel Modules** | All OOT modules compile clean, `check_syms.py` reports 0 unresolved/ordering errors |
| **CI/CD Pipeline** | GitHub Actions: automated cloud compilation & artifact packaging on every push |
| **Full Kernel Packaging** | CI produces `Image.gz` + flashable `boot_new.img` / `vendor_boot_new.img` / `dtbo_new.img` |
| **Mali r54p1 (`r54p1-11eac0`)** | OPPO MT6895 `mali-r54` (`mali_kbase.ko`, `mali_mgm.ko`, `mali_prot_alloc.ko`) integrated with optional QoS tolerance |
| **GPUEB 5.10 Bridge & GED Defer** | `gpufreq_xaga_legacy.c`, local spinlock IRQ flags, `-EPROBE_DEFER` before `/proc/ged`, `ged_dvfs_get_util_*` exports |
| **5.10 HWC, Modifiers, OVL & MML PQ** | `0xc0806445` layering ioctl, `0x0a..` modifiers, OVL alpha blend preservation (`mtk_fb_get_modifier`), and `mtk-mml-pq-core` translation |
| **Display Power & IRQ Safety** | `dsi0` `MT6895_POWER_DOMAIN_DISP`, `DSI`/`RDMA` IRQ quiesce, LK FB post-IOMMU unwind |
| **NXP NFC & eSE (`nxp_i2c`, `p73`)** | Built & matched by DT compatible (`qcom,nq-nci` / `nxp,p61`) to prevent `vendor.secure_element` pre-lockscreen freeze |
| **CPUFreq HW & FHCTL Guard** | `mediatek-cpufreq-hw.ko` (`policy0/4/7`) + `fhctl` `get_mcupm_ipidev()` / `get_gpueb_ipidev()` defer guards |
| **Fingerprint, Touch & Charging** | `goodix_cap`, `NVT36672C` + `xiaomi_touch`, `mt6375`, `bq28z610`, `ln8000`/`sc8551` |
| **Microtrust TEE & UFS Stability** | Beanpod TEE 520 (`isee.ko`) FBE decryption + `mt6363_vufs12` / `mt6363_vufs18` always-on regulators |
| **Packaging & Host Unit Tests** | `vrt-check.py`, `check_syms.py`, `fdtoverlay` checks, and 6 host C unit test suites (`gpufreq-xaga-legacy`, `xaga-layering-abi`, `xaga-plane-modifiers`, `xaga-pq-abi`, `xaga-ovl-blend`, `xaga-p73-open`) |

### 🧰 Next Device Test & Verification Steps

After CI finishes building and you download the `xaga-6.12-flashable-images` artifact (`boot_new.img`, `vendor_boot_new.img`, `dtbo_new.img`):

1. **Enter Fastboot** on Slot A (`fastboot getvar current-slot` -> verify `a`; keep your working stock Slot B or local stock backups untouched for recovery) and flash all three images:
   ```bash
   fastboot flash boot_a boot_new.img
   fastboot flash vendor_boot_a vendor_boot_new.img
   fastboot flash dtbo_a dtbo_new.img
   fastboot reboot
   ```
2. **Monitor host USB & ADB arrival cleanly** (to separate any reboot loop from a single continuous boot):
   ```bash
   journalctl -k -f | grep -iE "usb|tty|android|201c|adb"
   ```
3. **Once ADB comes up**, verify lockscreen/subsystem state before exercising UI:
   ```bash
   adb wait-for-device
   adb shell getprop sys.boot_completed
   adb shell 'dmesg | grep -iE "XAGA|mali|ged|gpufreq|p73|nxp|dsi|cpufreq"'
   adb shell 'ls -l /dev/mali0 /dev/p73 /sys/devices/system/cpu/cpufreq/'
   ```
   - Note: `console=tty0` is omitted and `xaga_skip_first_wfe` remains at its default `true` in `vendor_boot_new.img` (preventing the fbcon lock / white-screen Event 313 stall seen in Boot A).

### 🔧 Remaining Gaps

| # | Gap | Severity | Notes |
|---|-----|----------|-------|
| 1 | **On-Device Lockscreen Verification** | Active | New `mali-r54` + HWC/MML/GPUEB + `nxp_i2c`/`p73` + `cpufreq-hw` images build clean (`227+` `.ko`, `0` `check_syms` errors) and pass all 6 host ABI test suites; hardware flash test pending |
| 2 | **Audio DSP / IPI (`adsp/`, `audio_ipi/`)** | Deferred | Currently commented out in `drivers/misc/mediatek/Makefile`; add `audio_ipi_dma.c` queue-ready guard before re-enabling |
| 3 | **Camera ISP & Connectivity Bringup** | Deferred | Camera ISP/CCD (`camisp`, `ccd`) and extra MTK connectivity modules remain trimmed for initial lockscreen boot |
| 4 | **Touchscreen Firmware** | Verified on vendor | `nt36672c` firmware is loaded from `/vendor/firmware` on stock ROMs |

---

## License

Kernel and modules are licensed under the GNU General Public License (GPL) as declared in their respective source files.
