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
#define DEV_CLOSING (1 << 2)

struct transfer {
	uint8_t (*buf)[sizeof(((struct frame *)0)->buf)];
	uint32_t used;
};

struct dev_ctx {
	uint64_t status;
	struct list_head events;

	struct libusb_device *dev;
	struct libusb_device_handle *dh;
	struct libusb_device_descriptor dd;

	struct transfer transfer;
};

struct fd_event {
	int fd;
	struct list_head list;

	alignas(max_align_t) char src[];
};

static struct dev_ctx ctx = {
	.events = LIST_HEAD_INIT(ctx.events),
};

static void init_ctx(void)
{
	int err;
	size_t nalloc = bitsof(ctx.transfer.used) * sizeof(*ctx.transfer.buf);

	ctx.transfer.buf = mmap(NULL, nalloc, PROT_READ | PROT_WRITE,
				MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (ctx.transfer.buf == MAP_FAILED)
		die_errno("can't init transfer buffer");

	err = libusb_init_context(NULL, NULL, 0);
	if (err < 0)
		die_libusb(err, "can't init libusb context");
}

static int wakeup_libusb(void)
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

static void add_event_fd(int fd, short events, void *userdata)
{
	int err;
	struct fd_event *event = xmalloc(sizeof(*event) +
					 __event_source_nalloc);

	err = event_fd_add(event->src, fd, events, wakeup_libusb);
	if (err) {
		free(event);
		return;
	}

	event->fd = fd;
	list_add_tail(&event->list, &ctx.events);
}

static void del_event_fd(int fd, void *userdata)
{
	struct fd_event *event;

	list_foreach_entry(event, &ctx.events, list) {
		if (event->fd == fd) {
			event_fd_del(event->src);
			list_del(&event->list);

			free(event);
			break;
		}
	}
}

static void setup_event_fd(void)
{
	const struct libusb_pollfd **__fds;
	const struct libusb_pollfd **fds;

	if (!libusb_pollfds_handle_timeouts(NULL))
		die("platform doesn't support automatically waking up when a USB transfer timeout expires");

	__fds = libusb_get_pollfds(NULL);
	if (!__fds)
		die("can't retrieve libusb pollfds");

	for (fds = __fds; *fds; fds++)
		add_event_fd((*fds)->fd, (*fds)->events, NULL);

	libusb_set_pollfd_notifiers(NULL, add_event_fd, del_event_fd, NULL);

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

static void close_device(void)
{
	int err;

	if (ctx.transfer.used) {
		err = event_defer(close_device);
		if (err)
			die("device cleanup can't be done");
	} else {
		libusb_close(ctx.dh);
		ctx.status = 0;
	}
}

static int hotplug_cb(struct libusb_context *libusb, struct libusb_device *dev,
		      libusb_hotplug_event event, void *userdata)
{
	int err;

	switch (event) {
	/*
	 * With LIBUSB_HOTPLUG_ENUMERATE, the callback may be called twice for
	 * the arrival of the same device, once from
	 * libusb_hotplug_register_callback() and once from
	 * libusb_handle_events().
	 */
	case LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED:
		if (ctx.status & DEV_CLOSING)
			die("device arrived before cleanup is done");

		if (ctx.status & DEV_PLUGGED)
			break;

		ctx.dev = dev;
		libusb_get_device_descriptor(dev, &ctx.dd);

		err = libusb_open(dev, &ctx.dh);
		if (err) {
			error_libusb(err, "can't open device for I/O");
			break;
		}

		ctx.status |= DEV_PLUGGED;

		err = event_defer(claim_lcd_interface);
		if (err) {
			disable_device();
			break;
		}

		record("device %" PRIx16 ":%" PRIx16 " plugged",
		       ctx.dd.idVendor, ctx.dd.idProduct);

		break;

	/*
	 * With LIBUSB_HOTPLUG_ENUMERATE, the callback may be called for the
	 * removal of a device for which an arrived call was never made.
	 */
	case LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT:
		if (!(ctx.status & DEV_PLUGGED) || dev != ctx.dev)
			break;

		record("device %" PRIx16 ":%" PRIx16 " unplugged",
		       ctx.dd.idVendor, ctx.dd.idProduct);

		ctx.status = DEV_CLOSING;

		err = event_defer(close_device);
		if (err)
			die("device cleanup can't be done");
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
				      LIBUSB_HOTPLUG_MATCH_ANY, hotplug_cb,
				      NULL, NULL);
	if (err)
		die_libusb(err, "failed to register hotplug event callback");
}

void dev_init(void)
{
	init_ctx();
	setup_event_fd();
	enable_hotplug();
}

int dev_enabled(void)
{
	return ctx.status & DEV_ENABLED;
}

static void transfer_complete(struct libusb_transfer *transfer)
{
	typeof(ctx.transfer.buf) buf;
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
	slot = buf - ctx.transfer.buf;

	ctx.transfer.used &= ~(UINT32_C(1) << slot);
	libusb_free_transfer(transfer);
}

static unsigned int acquire_transfer_slot(void)
{
	unsigned int idx;

	for (idx = 0; idx < bitsof(ctx.transfer.used); idx++) {
		uint32_t mask;

		mask = UINT32_C(1) << idx;
		if (!(ctx.transfer.used & mask)) {
			ctx.transfer.used |= mask;
			return idx;
		}
	}

	return -1;
}

int dev_submit_frame(const uint8_t *buf, size_t size)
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
		libusb_free_transfer(transfer);
		return 1;
	}

	memcpy(ctx.transfer.buf[slot], buf, size);
	libusb_fill_bulk_transfer(transfer, ctx.dh, CONFIG_DEVICE_LCD_ENDPOINT,
				  ctx.transfer.buf[slot], size, transfer_complete,
				  &ctx.transfer.buf[slot],
				  CONFIG_DEVICE_TRANSFER_TIMEOUT);

	err = libusb_submit_transfer(transfer);
	if (err) {
		error_libusb(err, "can't submit transfer");
		ctx.transfer.used &= ~(UINT32_C(1) << slot);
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
