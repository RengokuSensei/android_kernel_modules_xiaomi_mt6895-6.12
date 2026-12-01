# SPDX-License-Identifier: GPL-2.0-only
#
# XAGA-PORT: Build mediatek-cpufreq-hw.ko so policy0/4/7 frequency scaling
# runs during Android boot instead of staying pinned at bootloader rate.
obj-$(CONFIG_DEVICE_MODULES_ARM_MEDIATEK_CPUFREQ_HW) += mediatek-cpufreq-hw.o
mediatek-cpufreq-hw-y := mediatek-cpufreq-hw_main.o mediatek-cpufreq-hw_fdvfs.o
ccflags-y += -Wno-unused-parameter -Wno-missing-prototypes -Wno-unused-variable \
	     -Wno-unused-function -Wno-unused-but-set-variable -Wno-sign-compare
