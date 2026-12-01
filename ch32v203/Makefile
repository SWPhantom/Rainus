# Build rainus.c plus the sources listed below. ch32fun supplies chip startup,
# register definitions and the linker/build rules. FatFs supplies file access.
TARGET := rainus
TARGET_MCU := CH32V203C8T6
TARGET_MCU_PACKAGE := CH32V203C8T6
CH32FUN_ROOT ?= ../../ch32fun
HOST_CC ?= cc
BUILD_UNIX_TIME ?= $(shell date -u +%s)
# 1 keeps the chip awake for USB serial; 0 sleeps between inputs.
DEBUG_USB ?= 0
# stop is the working field default; standby reproduces the failed wake test.
SLEEP_MODE ?= stop
# Number of sensor timestamps per automatic SD save.
LOG_BUFFER_LENGTH ?= 10
# 0 builds a separate power diagnostic: no SD initialization or saved records.
SD_ENABLED ?= 1
# STOP settings: normal, low (regulator), low_ram (no-SD RAM-voltage test).
# Field builds default to the tested low-power regulator. USB debugging stays
# awake and uses normal here so DEBUG_USB=1 works without a STOP override.
ifeq ($(DEBUG_USB),1)
STOP_POWER ?= normal
else
STOP_POWER ?= low
endif
ADDITIONAL_C_FILES := sd_spi.c rtc.c event.c chip_id.c log.c fatfs/ff.c
ifeq ($(SD_ENABLED),0)
TARGET := rainus_no_sd
ADDITIONAL_C_FILES := rtc.c event.c chip_id.c
else ifneq ($(SD_ENABLED),1)
$(error SD_ENABLED must be 0 or 1)
endif
ifeq ($(STOP_POWER),normal)
STOP_POWER_VALUE := 0
else ifeq ($(STOP_POWER),low)
STOP_POWER_VALUE := 1
else ifeq ($(STOP_POWER),low_ram)
STOP_POWER_VALUE := 2
else
$(error STOP_POWER must be normal, low or low_ram)
endif
ifneq ($(STOP_POWER),normal)
ifeq ($(STOP_POWER),low_ram)
ifneq ($(SD_ENABLED),0)
$(error The low-voltage RAM experiment requires SD_ENABLED=0)
endif
endif
ifneq ($(DEBUG_USB),0)
$(error STOP power options require DEBUG_USB=0)
endif
endif
ifeq ($(SLEEP_MODE),standby)
ifneq ($(DEBUG_USB),0)
$(error The STANDBY experiment requires DEBUG_USB=0)
endif
ifeq ($(STOP_POWER),low_ram)
$(error The STANDBY experiment uses normal RAM voltage; low_ram is STOP-only)
endif
STANDBY_VALUE := 1
TARGET := $(TARGET)_standby
else ifeq ($(SLEEP_MODE),stop)
STANDBY_VALUE := 0
ifneq ($(STOP_POWER),normal)
TARGET := $(TARGET)_$(STOP_POWER)
endif
else
$(error SLEEP_MODE must be stop or standby)
endif
# ch32fun normally expects TARGET.c. Every firmware variant uses rainus.c.
override FILES_TO_COMPILE = $(SYSTEM_C) rainus.c $(ADDITIONAL_C_FILES)
ifeq ($(DEBUG_USB),1)
ADDITIONAL_C_FILES += $(CH32FUN_ROOT)/extralibs/usbd.c
endif
EXTRA_CFLAGS += -Ifatfs -DRAINUS_BUILD_UNIX_TIME=$(BUILD_UNIX_TIME) -DRAINUS_DEBUG_USB=$(DEBUG_USB)
EXTRA_CFLAGS += -DLOG_BUFFER_LENGTH=$(LOG_BUFFER_LENGTH)
EXTRA_CFLAGS += -DRAINUS_SD_ENABLED=$(SD_ENABLED)
EXTRA_CFLAGS += -DRAINUS_STOP_POWER=$(STOP_POWER_VALUE)
EXTRA_CFLAGS += -DRAINUS_STANDBY=$(STANDBY_VALUE)

# Keep linker-script generation and all build products in this directory.
override GENERATED_LD_FILE := $(CURDIR)/$(TARGET).generated.ld

.DEFAULT_GOAL := build
include $(CH32FUN_ROOT)/ch32fun/ch32fun.mk

.PHONY: test clean cv_clean
test:
	$(HOST_CC) -std=c11 -Wall -Wextra -Werror event.c tests/event_test.c -o tests/event_test
	./tests/event_test
	$(HOST_CC) -std=c11 -Wall -Wextra -Werror chip_id.c tests/chip_id_test.c -o tests/chip_id_test
	./tests/chip_id_test
	$(HOST_CC) -std=c11 -Wall -Wextra -Ifatfs -DLOG_BUFFER_LENGTH=$(LOG_BUFFER_LENGTH) fatfs/ff.c log.c tests/fatfs_test.c -o tests/fatfs_test
	./tests/fatfs_test

# cv_clean comes from ch32fun and removes the firmware build products.
clean: cv_clean
	$(RM) $(call fixpath,ch32fun.o) $(call fixpath,tests/event_test) $(call fixpath,tests/chip_id_test) $(call fixpath,tests/fatfs_test) $(call fixpath,tests/time_policy_test)
	$(RM) rainus.elf rainus.bin rainus_ext.bin rainus.hex rainus.lst rainus.map rainus.generated.ld
	$(RM) rainus_low.elf rainus_low.bin rainus_low_ext.bin rainus_low.hex rainus_low.lst rainus_low.map rainus_low.generated.ld
	$(RM) rainus_no_sd.elf rainus_no_sd.bin rainus_no_sd_ext.bin rainus_no_sd.hex rainus_no_sd.lst rainus_no_sd.map rainus_no_sd.generated.ld
	$(RM) rainus_no_sd_low*.elf rainus_no_sd_low*.bin rainus_no_sd_low*.hex rainus_no_sd_low*.lst rainus_no_sd_low*.map rainus_no_sd_low*.generated.ld
	$(RM) rainus_standby.elf rainus_standby.bin rainus_standby_ext.bin rainus_standby.hex rainus_standby.lst rainus_standby.map rainus_standby.generated.ld
	$(RM) rainus_no_sd_standby.elf rainus_no_sd_standby.bin rainus_no_sd_standby_ext.bin rainus_no_sd_standby.hex rainus_no_sd_standby.lst rainus_no_sd_standby.map rainus_no_sd_standby.generated.ld
	$(MAKE) -C power_floor clean CH32FUN_ROOT="$(abspath $(CH32FUN_ROOT))"
