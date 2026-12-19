// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Trey Spooner
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "../pins.h"
#define BOARD_BT_MODULE_PROBE 1
#define PLATFORM_HRC7000_H
#define UART1_BASE 0x14040000u

static unsigned order, polls, received;
static bool powered;
static void hrc_uart_setup(uint32_t base, uint32_t baud)
{
	assert(order++ == 0 && base == UART1_BASE && baud == 115200u && !powered);
}
static void hrc_uart_rx_irq(uint32_t base, bool on)
{
	assert(order++ == 1 && base == UART1_BASE && !on && !powered);
}
static void hrc_uart_rx_clear(uint32_t base)
{
	assert(order++ == 2 && base == UART1_BASE && !powered);
}
static void hrc_pin_write(uint8_t pin, bool on)
{
	assert(order++ == 3 && pin == PIN_BT_ENABLE && on);
	powered = on;
}
static uint32_t hrc_uart_rx_isr(uint32_t base, void (*cb)(uint8_t, bool))
{
	assert(base == UART1_BASE && powered);
	polls++;
	uint32_t n = received;
	for (uint32_t i = 0; i < n; i++) {
		cb((uint8_t)(0x40u + i), (i & 1u) != 0);
	}
	received = 0;
	return n;
}
#include "../bt_probe.c"
int main(void)
{
	assert(!dm36_bt_probe_power() && !dm36_bt_probe_good() && !dm36_bt_probe_bad());
	dm36_bt_probe_poll();
	assert(polls == 0);
	dm36_bt_probe_start();
	assert(powered && order == 4 && dm36_bt_probe_power());
	received = 7;
	dm36_bt_probe_poll();
	assert(polls == 1 && dm36_bt_probe_good() == 4 && dm36_bt_probe_bad() == 3);
	assert(dm36_bt_probe_tail() == 0x40424446u);
	dm36_bt_probe_poll();
	assert(polls == 2 && dm36_bt_probe_good() == 4 && dm36_bt_probe_bad() == 3);
	// Counter saturation rather than wrap; no outgoing UART function exists.
	good = UINT32_MAX;
	bad = UINT32_MAX;
	received = 2;
	dm36_bt_probe_poll();
	assert(dm36_bt_probe_good() == UINT32_MAX && dm36_bt_probe_bad() == UINT32_MAX);
	puts("btProbeTest: startup sequence, module power, receive-only polling, counters passed");
	return 0;
}
