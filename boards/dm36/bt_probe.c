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
static volatile uint32_t good, bad, tail;
static bool started;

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
	hrc_pin_write(PIN_BT_ENABLE, true);
	started = true;
}

void dm36_bt_probe_poll(void)
{
	if (started) {
		// The UART helper drains at most 64 bytes. Poll rather than install
		// an IRQ on an undocumented connection.
		(void)hrc_uart_rx_isr(UART1_BASE, count_rx);
	}
}

bool dm36_bt_probe_power(void) { return started; }
uint32_t dm36_bt_probe_good(void) { return good; }
uint32_t dm36_bt_probe_bad(void) { return bad; }
uint32_t dm36_bt_probe_tail(void) { return tail; }
#endif
