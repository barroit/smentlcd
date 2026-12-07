/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef DEVICE_H
#define DEVICE_H

#include <stdint.h>

struct dev_stat {
	const char *vendor_id;
	const char *manufacturer;

	const char *product_id;
	const char *product;

	const char *device_version;
	const char *serial_number;
	const char *usb_version;

	const char *bus_number;
	const char *port_path;

	const char *device_address;
	const char *device_speed;
};

void dev_init(void);

void dev_setup_pollfd(void);

void dev_enable_hotplug(void);

int dev_enabled(void);

int dev_submit_frame(uint8_t *buf, unsigned int size, unsigned int idx);

void dev_stat(struct dev_stat *st);

#endif /* DEVICE_H */
