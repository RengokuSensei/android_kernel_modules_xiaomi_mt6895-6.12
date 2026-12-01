# SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note
KO_CODE_PATH := $(if $(filter /%,$(src)),,$(srctree)/)$(src)

ccflags-y += -I$(KO_CODE_PATH)/../../../gpu/arm/midgard/include
ccflags-y += -I$(KO_CODE_PATH)/../../../../include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/gpufreq
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/gpueb/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/trusted_mem
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/dma-buf/heaps
ccflags-y += -DCONFIG_MALI_MTK_GPU_PROTECTED_MEMORY_SUPPORT=1
ccflags-y += -Wno-unused-parameter -Wno-missing-prototypes -Wno-sign-compare \
	     -Wno-missing-field-initializers -Wno-unused-variable \
	     -Wno-unused-function -Wno-unused-but-set-variable
subdir-ccflags-y += $(ccflags-y)

ifeq ($(CONFIG_MALI_PROTECTED_MEMORY_ALLOCATOR), y)
obj-m += mali_prot_alloc.o
mali_prot_alloc-y := protected_memory_allocator.o
endif
