# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# Copyright (c) 2026 Trey Spooner
# Board wiring and layout: docs/spec/hardware-dm36.md.
include boards/dm32/board.mk
BOARD_DIRS := boards/dm36 $(BOARD_DIRS)
MCU_DEFS += -DBOARD_EXTERNAL_DESCRIPTOR -Iboards/dm36 -Iboards/dm32
# Bench-only Bluetooth power and passive UART1 RX test. Other boards and normal images are unchanged.
DM36_BT_PROBE ?= n
ifeq ($(DM36_BT_PROBE),y)
MCU_DEFS += -DBOARD_BT_MODULE_PROBE=1
endif
LDSCRIPT := boards/dm36/memory.ld
# Preserve the 48 KiB stock bootloader (hardware-dm36.md 2).
APP_BASE := 0x0300C000
# The board flash map reserves 0xE00000..0xEFFFFF before the native codeplug (hardware-dm36.md 10.3).
