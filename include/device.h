/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef DEVICE_H
#define DEVICE_H

#include <stddef.h>
#include <stdint.h>

#define DEV_PLUGGED (1 << 0)
#define DEV_ENABLED (1 << 1)

extern const uint64_t *__dev_state;

/**
 * macro dev_plugged - Check whether the device is connected.
 *
 * Return: Nonzero if connected, zero otherwise.
 */
#define dev_plugged (*__dev_state & DEV_PLUGGED)

/**
 * macro dev_enabled - Check whether the device is ready for I/O.
 *
 * Return: Nonzero if ready, zero otherwise.
 */
#define dev_enabled (*__dev_state & DEV_ENABLED)

/**
 * struct dev_stat - Formatted USB device status strings.
 * @vendor_id: Hexadecimal USB vendor ID.
 * @manufacturer: Manufacturer string descriptor, or %NULL on query failure.
 * @product_id: Hexadecimal USB product ID.
 * @product: Product string descriptor, or %NULL on query failure.
 * @device_version: Device release version.
 * @serial_number: Serial number string descriptor, or %NULL on query failure.
 * @usb_version: USB specification version.
 * @bus_number: USB bus number.
 * @port_path: USB port path from the root hub.
 * @device_address: USB device address on the bus.
 * @device_speed: Negotiated link speed, or %NULL if unknown.
 *
 * Strings remain valid until the next dev_stat() call.
 */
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

/**
 * dev_init() - Initialize the USB device subsystem.
 *
 * Must be called after event_init().
 */
void dev_init(void);

/**
 * dev_recover() - Re-enable a disabled device for I/O.
 *
 * The caller must ensure the device is connected and disabled.
 *
 * Return: Zero on success, 1 if transfers are still in flight, or -1 on
 * failure.
 */
int dev_recover(void);

/**
 * dev_submit_frame() - Submit an asynchronous bulk frame transfer to the LCD.
 * @buf: Encoded frame packet to transmit.
 * @len: Packet length in bytes.
 *
 * The caller must ensure the device is enabled and @len doesn't exceed
 * %PACKET_SIZE_MAX.
 *
 * Return: Zero on submission, 1 if transfer buffer slots are busy, or -1 on
 * failure.
 */
int dev_submit_frame(const uint8_t *buf, size_t len);

/**
 * dev_stat() - Populate USB device status strings.
 * @st: Destination structure to fill.
 *
 * The caller must ensure the device is enabled.
 */
void dev_stat(struct dev_stat *st);

#endif /* DEVICE_H */
