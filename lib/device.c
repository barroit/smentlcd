// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "device.h"

#include <inttypes.h>
#include <stdalign.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "calc.h"
#include "event.h"
#include "libusb.h"
#include "list.h"
#include "log.h"
#include "playback.h"
#include "xalloc.h"

#define USB_PORT_DEPTH 7

#define libusb_hotplug_register libusb_hotplug_register_callback

#define DEV_PLUGGED (1 << 0)
#define DEV_ENABLED (1 << 1)

struct transfer_buffer {
	uint8_t (*buf)[sizeof(((struct frame *)0)->buf)];
	uint32_t used;
};

struct dev_ctx {
	uint32_t status;
	struct list_head events;

	struct libusb_device *dev;
	struct libusb_device_handle *dh;
	struct libusb_device_descriptor dd;

	struct transfer_buffer tb;
};

struct pollfd_event {
	int fd;
	struct list_head list;

	alignas(max_align_t) char src[];
};

int dev_wake_libusb(void);

static struct dev_ctx ctx;

int dev_wake_libusb(void)
{
	int err;
	struct timeval tv = { 0 };

	err = libusb_handle_events_timeout(NULL, &tv);
	if (err < 0) {
		error_libusb(err, "libusb can't handle pending events");
		return -1;
	}

	return 0;
}

static void init_ctx(void)
{
	int err;

	list_head_init(&ctx.events);

	ctx.tb.buf = mmap(NULL, bitsof(ctx.tb.used) * sizeof(*ctx.tb.buf),
			  PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
			  -1, 0);
	if (ctx.tb.buf == MAP_FAILED)
		die_errno("can't init transfer buffer");

	err = libusb_init_context(NULL, NULL, 0);
	if (err < 0)
		die_libusb(err, "unable to init libusb context");
}

static void watch_pollfd(int fd, short events, void *userdata)
{
	int err;
	struct pollfd_event *event = xmalloc(sizeof(*event) + event_src_size);

	err = event_watch_pollfd(event->src, fd, events);
	if (err) {
		free(event);
		return;
	}

	event->fd = fd;
	list_add_tail(&event->list, &ctx.events);
}

static void unwatch_pollfd(int fd, void *userdata)
{
	struct pollfd_event *event;

	list_foreach_entry(event, &ctx.events, list) {
		if (event->fd == fd) {
			event_unwatch_pollfd(event->src);
			list_del(&event->list);

			free(event);
			break;
		}
	}
}

static void setup_pollfd(void)
{
	const struct libusb_pollfd **__fds;
	const struct libusb_pollfd **fds;

	if (!libusb_pollfds_handle_timeouts(NULL))
		die("platform doesn't support automatically waking up when a USB transfer timeout expires");

	__fds = libusb_get_pollfds(NULL);
	if (!__fds)
		die("can't retrieve libusb pollfds");

	for (fds = __fds; *fds; fds++)
		watch_pollfd((*fds)->fd, (*fds)->events, NULL);

	libusb_set_pollfd_notifiers(NULL, watch_pollfd, unwatch_pollfd, NULL);

	libusb_free_pollfds(__fds);
}

static void disable_device(void)
{
	ctx.status &= ~DEV_ENABLED;
	record("device disabled");
}

static void claim_lcd_interface(void)
{
	int err;

	if (!(ctx.status & DEV_PLUGGED))
		return;

	err = libusb_claim_interface(ctx.dh, 0);
	if (err) {
		error_libusb(err, "can't claim device interface for LCD I/O");
		disable_device();
	} else {
		ctx.status |= DEV_ENABLED;
	}
}

static int handle_hotplug(struct libusb_context *libusb,
			  struct libusb_device *dev,
			  libusb_hotplug_event event, void *userdata)
{
	int err;

	switch (event) {
	case LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED:
		if (ctx.status & DEV_PLUGGED)
			break;

		ctx.status |= DEV_PLUGGED;

		ctx.dev = dev;
		libusb_get_device_descriptor(dev, &ctx.dd);

		record("device %" PRIx16 ":%" PRIx16 " plugged",
		       ctx.dd.idVendor, ctx.dd.idProduct);

		err = libusb_open(dev, &ctx.dh);
		if (err) {
			error_libusb(err, "can't open device for I/O");
			return 0;
		}

		err = event_sched_once(claim_lcd_interface);
		if (err) {
			disable_device();
			break;
		}

		break;

	case LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT:
		libusb_close(ctx.dh);
		exit(39);
	}

	return 0;
}

static void enable_hotplug(void)
{
	int err;

	err = libusb_hotplug_register(NULL,
				      LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED |
				      LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT,
				      LIBUSB_HOTPLUG_ENUMERATE,
				      CONFIG_DEVICE_VID, CONFIG_DEVICE_PID,
				      LIBUSB_HOTPLUG_MATCH_ANY,
				      handle_hotplug, NULL, NULL);
	if (err)
		die_libusb(err, "failed to register hotplug event callback");
}

void dev_init(void)
{
	init_ctx();
	setup_pollfd();
	enable_hotplug();
}

int dev_enabled(void)
{
	return ctx.status & DEV_ENABLED;
}

static void handle_transfer_done(struct libusb_transfer *transfer)
{
	typeof(ctx.tb.buf) buf;
	unsigned int slot;

	switch (transfer->status) {
	case LIBUSB_TRANSFER_NO_DEVICE:
		error("device disconnected during frame transfer");
		disable_device();
		break;
	case LIBUSB_TRANSFER_TIMED_OUT:
		warn("frame transfer timed out");
		break;
	case LIBUSB_TRANSFER_STALL:
		error("device state corrupted");
		disable_device();
		break;
	}

	buf = transfer->user_data;
	slot = buf - ctx.tb.buf;

	ctx.tb.used &= ~(UINT32_C(1) << slot);
	libusb_free_transfer(transfer);
}

static unsigned int acquire_transfer_slot(void)
{
	unsigned int idx;

	for (idx = 0; idx < bitsof(ctx.tb.used); idx++) {
		uint32_t mask;

		mask = UINT32_C(1) << idx;
		if (!(ctx.tb.used & mask)) {
			ctx.tb.used |= mask;
			return idx;
		}
	}

	return -1;
}

int dev_submit_frame(uint8_t *buf, unsigned int size, unsigned int idx)
{
	int err;
	unsigned int slot;
	struct libusb_transfer *transfer;

	transfer = libusb_alloc_transfer(0);
	if (!transfer) {
		error_libusb(LIBUSB_ERROR_NO_MEM,
			     "can't allocate USB transfer");
		return -1;
	}

	slot = acquire_transfer_slot();
	if (slot == -1) {
		warn("frame %u dropped due to transfer buffer slot exhaustion",
		     idx);
		libusb_free_transfer(transfer);
		return 0;
	}

	memcpy(ctx.tb.buf[slot], buf, size);
	libusb_fill_bulk_transfer(transfer, ctx.dh, CONFIG_DEVICE_LCD_ENDPOINT,
				  ctx.tb.buf[slot], size, handle_transfer_done,
				  &ctx.tb.buf[slot],
				  CONFIG_DEVICE_TRANSFER_TIMEOUT);

	err = libusb_submit_transfer(transfer);
	if (err) {
		error_libusb(err, "can't submit transfer");
		ctx.tb.used &= ~(UINT32_C(1) << slot);
		libusb_free_transfer(transfer);
		return -1;
	}

	return 0;
}

static const char *query_vendor_id(void)
{
	static char buf[sizeof("0x3939")];

	snprintf(buf, sizeof(buf), "0x%04" PRIx16, ctx.dd.idVendor);
	return buf;
}

static const char *query_manufacturer(void)
{
	int err;
	static char buf[LIBUSB_DEVICE_STRING_BYTES_MAX];

	err = libusb_get_device_string(ctx.dev,
				       LIBUSB_DEVICE_STRING_MANUFACTURER, buf,
				       sizeof(buf));
	if (err < 0) {
		warn_libusb(err, "failed to query manufacturer name");
		return NULL;
	}

	return buf;
}

static const char *query_product_id(void)
{
	static char buf[sizeof("0x3939")];

	snprintf(buf, sizeof(buf), "0x%04" PRIx16, ctx.dd.idProduct);
	return buf;
}

static const char *query_product(void)
{
	int err;
	static char buf[LIBUSB_DEVICE_STRING_BYTES_MAX];

	err = libusb_get_device_string(ctx.dev, LIBUSB_DEVICE_STRING_PRODUCT,
				       buf, sizeof(buf));
	if (err < 0) {
		warn_libusb(err, "failed to query product name");
		return NULL;
	}

	return buf;
}

static const char *query_device_version(void)
{
	uint8_t major = ctx.dd.bcdDevice >> 8;
	uint8_t minor = ctx.dd.bcdDevice & 0xff;
	static char buf[digitsof(major) + 1 + digitsof(minor) + 1];

	snprintf(buf, sizeof(buf), "%" PRIx16 ".%" PRIx16, major, minor);
	return buf;
}

static const char *query_serial_number(void)
{
	int err;
	static char buf[LIBUSB_DEVICE_STRING_BYTES_MAX];

	err = libusb_get_device_string(ctx.dev,
				       LIBUSB_DEVICE_STRING_SERIAL_NUMBER, buf,
				       sizeof(buf));
	if (err < 0) {
		warn_libusb(err, "failed to query serial number");
		return NULL;
	}

	return buf;
}

static const char *query_usb_version(void)
{
	uint8_t major = ctx.dd.bcdUSB >> 8;
	uint8_t minor = ctx.dd.bcdUSB & 0xff;
	static char buf[digitsof(major) + 1 + digitsof(minor) + 1];

	snprintf(buf, sizeof(buf), "%" PRIx16 ".%" PRIx16, major, minor);
	return buf;
}

static const char *query_bus_number(void)
{
	uint8_t bus = libusb_get_bus_number(ctx.dev);
	static char buf[digitsof(bus) + 1];

	snprintf(buf, sizeof(buf), "%" PRIu8, bus);
	return buf;
}

static const char *query_port_path(void)
{
	int depth;
	unsigned int idx;
	uint8_t port[USB_PORT_DEPTH];
	static char buf[(digitsof(*port) + 3) * (sizeof_array(port) - 1) +
			digitsof(*port) + 1];
	char *ptr = buf;

	/*
	 * Never returns an error.
	 */
	depth = libusb_get_port_numbers(ctx.dev, port, sizeof(port));
	for (idx = 0; idx < depth; idx++)
		ptr += sprintf(ptr, "%s%" PRIu8, !idx ? "" : " . ", port[idx]);
	*ptr = 0;

	return buf;
}

static const char *query_device_address(void)
{
	uint8_t addr = libusb_get_device_address(ctx.dev);
	static char buf[digitsof(addr) + 1];

	snprintf(buf, sizeof(buf), "%" PRIu8, addr);
	return buf;
}

static const char *query_device_speed(void)
{
	switch (libusb_get_device_speed(ctx.dev)) {
	case LIBUSB_SPEED_LOW:
		return "1.5 Mbit/s";
	case LIBUSB_SPEED_FULL:
		return "12 Mbit/s";
	case LIBUSB_SPEED_HIGH:
		return "480 Mbit/s";
	case LIBUSB_SPEED_SUPER:
		return "5000 Mbit/s";
	case LIBUSB_SPEED_SUPER_PLUS:
		return "10000 Mbit/s";
	case LIBUSB_SPEED_SUPER_PLUS_X2:
		return "20000 Mbit/s";
	default:
		return NULL;
	}
}

void dev_stat(struct dev_stat *st)
{
	st->vendor_id = query_vendor_id();
	st->manufacturer = query_manufacturer();

	st->product_id = query_product_id();
	st->product = query_product();

	st->device_version = query_device_version();
	st->serial_number = query_serial_number();
	st->usb_version = query_usb_version();

	st->bus_number = query_bus_number();
	st->port_path = query_port_path();

	st->device_address = query_device_address();
	st->device_speed = query_device_speed();
}
