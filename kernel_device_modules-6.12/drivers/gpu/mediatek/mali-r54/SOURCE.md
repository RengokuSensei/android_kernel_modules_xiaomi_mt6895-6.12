# Source provenance

- Upstream: https://github.com/oppo-source/android_kernel_modules_oppo_mt6896
- Branch: `oppo/mt6896_b_16.0_reno12`
- Commit: `b2a3ce0fdc08ba81f639e57d7652a7bd13a67788`
- Directory: `vendor/mediatek/kernel_modules/gpu/gpu_mali/mali_avalon/a16w`
- Release: Mali r54p1-11eac0, UK ABI 1.38 (the upstream Bazel build defines the release name).

Preserve the individual source files' copyright and license notices.
`LICENSE` contains the GPL version 2 license text.

Local integration:

- Derive the classic midgard Kbuild from the upstream `Makefile.mtk_bak`.
- Keep the module name `mali_kbase` for the xaga module manifest.
- Set the upstream release string and add a Kbuild for the supplied MT6895 platform source.
- Supply header paths for this repository's split `vendor/device_modules` layout.
- Build MGM and PMA with `scripts/gpu/a16w-6.12.Kbuild` from this same source revision.
- Use the upstream base/MT6895 config fragments via `scripts/build-gpu.sh`.

- Keep the successful kbase probe result when optional GPU bandwidth accounting is unavailable.
  On xaga there is no GPU QoS record-memory DT node; the helper returns an error after
  the core has already registered mali0. Propagating that error leaves an unbound device.

The OPPO reference source tree is kept untouched.
