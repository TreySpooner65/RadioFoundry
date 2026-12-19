// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Trey Spooner
// DM-32UV debug link view keys (the `board` section, docs/spec/debuglink.md 3.7; key list in
// docs/spec/hardware-dm32.md 9): what a HIL test needs to see of the speaker path and the receiver
#include "config.h"
#if CONFIG_DEBUGLINK	// the whole file
#include "dm32.h"
#include "debuglink/dl_fmt.h"
#if defined(BOARD_BT_MODULE_PROBE)
#include "bt_probe.h"
#endif

bool dm32_view_line(uint8_t i, char *buf, uint8_t len)
{
	switch (i) {
	case 0:		// who keeps the speaker amplifier on (dm32_amp_users): 0 while nothing plays
		dl_fmt(buf, len, "amp_users=0x%02x", (unsigned)dm32_amp_users());
		return true;
	case 1: {	// the FD6818's receive gain word in force (0x13, hardware-dm32.md 8.4), read from the chip
		uint32_t v = 0;
		if (!dm32_chip_reg(0, 0, 0x13, &v, false)) {
			return false;
		}
		dl_fmt(buf, len, "rx_gain=0x%04x", (unsigned)v);
		return true;
	}
#if defined(BOARD_BT_MODULE_PROBE)
	case 2:
		dl_fmt(buf, len, "bt_probe=%u", (unsigned)dm36_bt_probe_power());
		return true;
	case 3:
		dl_fmt(buf, len, "bt_rx_baud=115200");
		return true;
	case 4:
		dl_fmt(buf, len, "bt_rx_good=%lu", (unsigned long)dm36_bt_probe_good());
		return true;
	case 5:
		dl_fmt(buf, len, "bt_rx_bad=%lu", (unsigned long)dm36_bt_probe_bad());
		return true;
	case 6:
		dl_fmt(buf, len, "bt_rx_tail=0x%08lx", (unsigned long)dm36_bt_probe_tail());
		return true;
#endif
	default:
		return false;
	}
}

#endif
