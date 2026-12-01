# SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note
KO_CODE_PATH := $(if $(filter /%,$(src)),,$(srctree)/)$(src)

ccflags-y += -I$(KO_CODE_PATH)/../../../gpu/arm/midgard/include
ccflags-y += -I$(KO_CODE_PATH)/../../../../include
ccflags-y += -Wno-unused-parameter -Wno-missing-prototypes -Wno-sign-compare \
	     -Wno-missing-field-initializers -Wno-unused-variable \
	     -Wno-unused-function -Wno-unused-but-set-variable
subdir-ccflags-y += $(ccflags-y)

ifeq ($(CONFIG_MALI_MEMORY_GROUP_MANAGER), y)
obj-m += mali_mgm.o
mali_mgm-y := memory_group_manager.o
endif
