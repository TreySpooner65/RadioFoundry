// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Trey Spooner
// Bench-only: use the documented module power net, and listen on the
// already-muxed UART1 RX pad. Neither its connection to the module nor its
// baud is established. No UART TX, AT dialect, GATT service or CPS bridge
// is assumed. Debug counters measure sampled RX, not complete packets.
#if defined(BOARD_BT_MODULE_PROBE)
#include "bt_probe.h"
#include "platform.h"
#include "pins.h"
#include <string.h>
static volatile uint32_t good, bad, tail;
static bool started;
static volatile bool powered;

static void count_rx(uint8_t byte, bool flagged)
{
	if (flagged) {
		if (bad != UINT32_MAX) bad++;
	} else {
		if (good != UINT32_MAX) good++;
		tail = (tail << 8) | byte;
	}
}

void dm36_bt_probe_start(void)
{
	// Board reset already holds PTB16 low. Configure only the existing UART
	// receiver and do not change any mux, directions or unused GPIOs.
	hrc_uart_setup(UART1_BASE, 115200u);
	hrc_uart_rx_irq(UART1_BASE, false);
	hrc_uart_rx_clear(UART1_BASE);
	started = true;
#if !CONFIG_BT
	// The original passive probe remains usable in a build without the menu.
	hrc_pin_write(PIN_BT_ENABLE, true);
	powered = true;
#endif
}

void dm36_bt_probe_poll(void)
{
	if (powered) {
		// The UART helper drains at most 64 bytes. Poll rather than install
		// an IRQ on an undocumented connection.
		(void)hrc_uart_rx_isr(UART1_BASE, count_rx);
	}
}

bool dm36_bt_probe_power(void) { return powered; }
uint32_t dm36_bt_probe_good(void) { return good; }
uint32_t dm36_bt_probe_bad(void) { return bad; }
uint32_t dm36_bt_probe_tail(void) { return tail; }

#if CONFIG_BT
static void probe_config(const hal_bt_config_t *c)
{
	if (!started || powered == c->on)
		return;
	// Do not reconfigure the pins or send anything on the undocumented UART.
	hrc_pin_write(PIN_BT_ENABLE, c->on);
	powered = c->on;
}

static void probe_status(hal_bt_status_t *st)
{
	memset(st, 0, sizeof(*st));
	st->state = powered ? HAL_BT_STARTING : HAL_BT_OFF;
	// Power requested is not evidence of module presence or a connection.
}

static uint8_t probe_peers(uint8_t list, uint8_t first, hal_bt_peer_t *out, uint8_t max)
{
	(void)list; (void)first; (void)out; (void)max;
	return 0;
}
static bool no_scan(bool ptt) { (void)ptt; return false; }
static bool no_peer(const hal_bt_peer_t *p) { (void)p; return false; }
static bool no_text(const char *text) { (void)text; return false; }
static bool no_allow(const uint8_t addr[6], uint8_t uses) { (void)addr; (void)uses; return false; }
static uint8_t no_caps(void) { return HAL_BT_CAP_LE | HAL_BT_CAP_NAME | HAL_BT_CAP_PIN |
	HAL_BT_CAP_LEVELS | HAL_BT_CAP_DATA; }

const hal_bt_t dm36_bt_probe_hal = {
	.status = probe_status,
	.peers = probe_peers,
	.config = probe_config,
	.scan = no_scan,
	.connect = no_peer,
	.disconnect = no_peer,
	.set_name = no_text,
	.set_pin = no_text,
	.allow = no_allow,
	.lacks = no_caps,
	.power_only = true,
};
#endif
#endif
