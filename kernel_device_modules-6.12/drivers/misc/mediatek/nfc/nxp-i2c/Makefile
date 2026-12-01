#
# Makefile for nfc devices
#
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/pmic/include
ccflags-y += -Wno-unused-parameter -Wno-missing-prototypes -Wno-unused-variable \
	     -Wno-unused-function -Wno-unused-but-set-variable -Wno-sign-compare

obj-$(CONFIG_NFC_NXP_I2C)		+= nxp_i2c.o
nxp_i2c-objs				:= common.o common_ese.o i2c_drv.o
ccflags-y				+= -DDEBUG
