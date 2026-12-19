// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Trey Spooner
#ifndef DM36_BT_PROBE_H
#define DM36_BT_PROBE_H
#include <stdbool.h>
#include <stdint.h>
#include "config.h"
#if CONFIG_BT
#include "hal_bt.h"
extern const hal_bt_t dm36_bt_probe_hal;
#endif
void dm36_bt_probe_start(void);
void dm36_bt_probe_poll(void);
bool dm36_bt_probe_power(void);
uint32_t dm36_bt_probe_good(void);
uint32_t dm36_bt_probe_bad(void);
uint32_t dm36_bt_probe_tail(void);
#endif
