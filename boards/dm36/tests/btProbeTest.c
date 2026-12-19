// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Trey Spooner
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "../pins.h"
#define BOARD_BT_MODULE_PROBE 1
#define CONFIG_BT 1
#define PLATFORM_HRC7000_H
#define UART1_BASE 0x14040000u

static unsigned order, polls, received;
static bool pin_powered;
static void hrc_uart_setup(uint32_t base, uint32_t baud)
{
	assert(order++ == 0 && base == UART1_BASE && baud == 115200u && !pin_powered);
}
static void hrc_uart_rx_irq(uint32_t base, bool on)
{
	assert(order++ == 1 && base == UART1_BASE && !on && !pin_powered);
}
static void hrc_uart_rx_clear(uint32_t base)
{
	assert(order++ == 2 && base == UART1_BASE && !pin_powered);
}
static void hrc_pin_write(uint8_t pin, bool on)
{
	assert(order >= 3 && pin == PIN_BT_ENABLE && on != pin_powered);
	order++;
	pin_powered = on;
}
static uint32_t hrc_uart_rx_isr(uint32_t base, void (*cb)(uint8_t, bool))
{
	assert(base == UART1_BASE && pin_powered);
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
	assert(!pin_powered && order == 3 && !dm36_bt_probe_power());
	hal_bt_config_t c = { .on = true };
	hal_bt_status_t st;
	assert(dm36_bt_probe_hal.power_only && dm36_bt_probe_hal.stream == NULL);
	dm36_bt_probe_hal.status(&st);
	assert(!st.present && st.state == HAL_BT_OFF);
	dm36_bt_probe_hal.config(&c);
	assert(pin_powered && order == 4 && dm36_bt_probe_power());
	dm36_bt_probe_hal.config(&c);
	assert(order == 4);
	dm36_bt_probe_hal.status(&st);
	assert(!st.present && st.state == HAL_BT_STARTING && st.links == 0);
	assert(!dm36_bt_probe_hal.scan(false) && !dm36_bt_probe_hal.set_name("test"));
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
	c.on = false;
	dm36_bt_probe_hal.config(&c);
	assert(!pin_powered && order == 5 && !dm36_bt_probe_power());
	unsigned before = polls;
	dm36_bt_probe_poll();
	assert(polls == before);
	dm36_bt_probe_hal.status(&st);
	assert(!st.present && st.state == HAL_BT_OFF);
	c.on = true;
	dm36_bt_probe_hal.config(&c);
	assert(pin_powered && order == 6 && dm36_bt_probe_power());
	puts("btProbeTest: startup, on/off, truthful state, receive-only polling, counters passed");
	return 0;
}
