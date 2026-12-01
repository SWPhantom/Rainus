TARGET := testus
TARGET_MCU := CH32V203C8T6
TARGET_MCU_PACKAGE := CH32V203C8T6
CH32FUN_ROOT ?= ../../../ch32fun
HOST_CC ?= cc

# Optional one-run override: TESTUS_REPEATS=4 ./deploy.sh
ifneq ($(strip $(TESTUS_REPEATS)),)
EXTRA_CFLAGS += -DTESTUS_REPEATS=$(TESTUS_REPEATS)
endif

override GENERATED_LD_FILE := $(CURDIR)/testus.generated.ld
.DEFAULT_GOAL := build
include $(CH32FUN_ROOT)/ch32fun/ch32fun.mk

.PHONY: test clean cv_clean
test:
	$(HOST_CC) -std=c11 -Wall -Wextra -Werror -Itests -DTESTUS_REPEATS=4 tests/testus_test.c -o tests/testus_test
	./tests/testus_test
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Itests -DTESTUS_REPEATS=5760 tests/testus_test.c -o tests/testus_test
	./tests/testus_test

clean: cv_clean
	$(RM) tests/testus_test
