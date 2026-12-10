# ch32v003fun (the ch32fun tree). CI clones it and passes CH32FUN.
CH32FUN ?= $(abspath ../../../ch32v003fun/ch32fun)

# Ubuntu splits the headers out of gcc-riscv64-unknown-elf.
ifneq ($(wildcard /usr/lib/picolibc/riscv64-unknown-elf/include/stdio.h),)
NEWLIB ?= /usr/lib/picolibc/riscv64-unknown-elf/include
endif

ifeq ($(wildcard $(CH32FUN)/ch32fun.mk),)
$(error Set CH32FUN to ch32v003fun/ch32fun)
endif

# GCC 14 rejects csr instructions unless the zicsr extension is named.
# EXTRA_CFLAGS is applied after ch32fun's -march, so this one wins.
EXTRA_CFLAGS += -march=rv32ec_zicsr -mabi=ilp32e

TARGET := dock
TARGET_MCU := CH32V003

# CH32V003F4P6: 16 KiB flash, 2 KiB SRAM. text+data is what sits in flash.
FLASH_LIMIT := 16384
SRAM_LIMIT := 2048

all : build

include $(CH32FUN)/ch32fun.mk

build : size-check

.PHONY : size-check flash
flash : cv_flash

# Berkeley size: flash = text + data, SRAM = data + bss.
# The linker script also rejects a section that spills past 16K/2K.
size-check : $(TARGET).elf
	@echo "---- dock image size (CH32V003F4P6: 16 KiB flash, 2 KiB SRAM) ----"
	@set -e; \
	line=$$($(PREFIX)-size $(TARGET).elf | awk 'NR==2 {print $$1, $$2, $$3}'); \
	set -- $$line; \
	text=$$1; data=$$2; bss=$$3; \
	flash=$$((text + data)); \
	sram=$$((data + bss)); \
	$(PREFIX)-size $(TARGET).elf; \
	echo "text $$text  data $$data  bss $$bss"; \
	echo "flash (text+data) $$flash / $(FLASH_LIMIT) bytes"; \
	echo "sram  (data+bss)  $$sram / $(SRAM_LIMIT) bytes"; \
	echo "sram headroom     $$(( $(SRAM_LIMIT) - sram )) bytes"; \
	if [ "$$flash" -gt $(FLASH_LIMIT) ] || [ "$$sram" -gt $(SRAM_LIMIT) ]; then \
		echo "error: image does not fit the CH32V003F4P6"; \
		exit 1; \
	fi

clean : cv_clean
