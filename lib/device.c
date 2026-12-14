// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "device.h"

#include <assert.h>
#include <inttypes.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#include "calc.h"
#include "event.h"
#include "libusb.h"
#include "list.h"
#include "log.h"
#include "packet.h"
#include "xalloc.h"

#define USB_PORT_DEPTH 7

#define LCD_INTERFACE 0
#define LCD_ENDPOINT  0x01

#define DEV_PLUGGED (1 << 0)
#define DEV_ENABLED (1 << 1)
#define DEV_CLOSING (1 << 2)

struct xfer {
	uint8_t (*buf)[PACKET_SIZE_MAX];
	uint32_t used;
};

struct timeout {
	uint64_t ts[CONFIG_DEV_XFER_TIMEOUT_LIMIT];
	size_t idx;
	size_t fill;
};

struct dev_ctx {
	uint64_t state;
	struct list_head events;

	struct libusb_device *dev;
	struct libusb_device_handle *dh;
	struct libusb_device_descriptor dd;

	struct xfer xfer;
	struct timeout timeout;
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
	size_t nalloc = bitsof(ctx.xfer.used) * sizeof(*ctx.xfer.buf);

	ctx.xfer.buf = mmap(NULL, nalloc, PROT_READ | PROT_WRITE,
				MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (ctx.xfer.buf == MAP_FAILED)
		die_errno("can't init transfer buffer");

	err = libusb_init_context(NULL, NULL, 0);
	if (err < 0)
		die_libusb(err, "can't init libusb context");
}

static int poll_libusb(void)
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

static void add_fd_event(int fd, short events, void *userdata)
{
	struct fd_event *event = xmalloc(sizeof(*event) +
					 __event_source_nalloc);

	event_fd_add(event->src, fd, events, poll_libusb);

	event->fd = fd;
	list_add_tail(&event->list, &ctx.events);
}

static void del_fd_event(int fd, void *userdata)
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

static void setup_fd_events(void)
{
	const struct libusb_pollfd **__fds;
	const struct libusb_pollfd **fds;

	if (!libusb_pollfds_handle_timeouts(NULL))
		die("platform doesn't support automatically waking up when a USB transfer timeout expires");

	__fds = libusb_get_pollfds(NULL);
	if (!__fds)
		die("can't retrieve libusb pollfds");

	for (fds = __fds; *fds; fds++)
		add_fd_event((*fds)->fd, (*fds)->events, NULL);

	libusb_set_pollfd_notifiers(NULL, add_fd_event, del_fd_event, NULL);

	libusb_free_pollfds(__fds);
}

static void disable_device(void)
{
	ctx.state &= ~DEV_ENABLED;
	record("device disabled");
}

static void claim_lcd_interface(void)
{
	int err;

	if (!(ctx.state & DEV_PLUGGED))
		return;

	err = libusb_claim_interface(ctx.dh, LCD_INTERFACE);
	if (err) {
		error_libusb(err, "can't claim device interface for LCD I/O");
		disable_device();
	} else {
		ctx.timeout.idx = 0;
		ctx.timeout.fill = 0;
		ctx.state |= DEV_ENABLED;
	}
}

static void close_device(void)
{
	if (ctx.xfer.used) {
		event_defer(close_device);
	} else {
		libusb_close(ctx.dh);
		ctx.state = 0;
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
		if (ctx.state & DEV_CLOSING)
			die("device arrived before cleanup is done");

		if (ctx.state & DEV_PLUGGED)
			break;

		ctx.dev = dev;
		libusb_get_device_descriptor(dev, &ctx.dd);

		err = libusb_open(dev, &ctx.dh);
		if (err) {
			error_libusb(err, "can't open device for I/O");
			break;
		}

		ctx.state |= DEV_PLUGGED;

		event_defer(claim_lcd_interface);
		record("device %" PRIx16 ":%" PRIx16 " plugged",
		       ctx.dd.idVendor, ctx.dd.idProduct);

		break;

	/*
	 * With LIBUSB_HOTPLUG_ENUMERATE, the callback may be called for the
	 * removal of a device for which an arrived call was never made.
	 */
	case LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT:
		if (!(ctx.state & DEV_PLUGGED) || dev != ctx.dev)
			break;

		record("device %" PRIx16 ":%" PRIx16 " unplugged",
		       ctx.dd.idVendor, ctx.dd.idProduct);

		ctx.state = DEV_CLOSING;
		event_defer(close_device);
	}

	return 0;
}

static void enable_hotplug(void)
{
	int err;

	err = libusb_hotplug_register_callback(
		NULL, LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED |
		      LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT,
		LIBUSB_HOTPLUG_ENUMERATE, 0x256f, 0xc633,
		LIBUSB_HOTPLUG_MATCH_ANY, hotplug_cb, NULL, NULL);
	if (err)
		die_libusb(err, "failed to register hotplug event callback");
}

void dev_init(void)
{
	init_ctx();
	setup_fd_events();
	enable_hotplug();
}

int dev_plugged(void)
{
	return ctx.state & DEV_PLUGGED;
}

int dev_enabled(void)
{
	return ctx.state & DEV_ENABLED;
}

int dev_recover(void)
{
	int err;

	if (ctx.xfer.used)
		return 1;

	err = libusb_claim_interface(ctx.dh, LCD_INTERFACE);
	if (err) {
		error_libusb(err, "can't claim device interface for LCD I/O");
		return -1;
	}

	err = libusb_clear_halt(ctx.dh, LCD_ENDPOINT);
	if (err) {
		error_libusb(err, "can't clear halt on LCD endpoint");
		return -1;
	}

	ctx.timeout.idx = 0;
	ctx.timeout.fill = 0;

	ctx.state |= DEV_ENABLED;
	record("device enabled");

	return 0;
}

static void account_timeout(size_t required, size_t actual)
{
	int err;
	struct timespec ts;
	uint64_t now;
	struct timeout *ring = &ctx.timeout;

	if (!dev_enabled()) {
		warn("in-flight frame transfer timed out (sent %zu/%zu bytes)",
		     actual, required);
		return;
	} else {
		warn("frame transfer timed out (sent %zu/%zu bytes)",
		     actual, required);
	}

	err = clock_gettime(CLOCK_MONOTONIC, &ts);
	assert(!err);

	now = (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
	ring->ts[ring->idx] = now;

	ring->idx = (ring->idx + 1) % CONFIG_DEV_XFER_TIMEOUT_LIMIT;
	if (ring->fill < CONFIG_DEV_XFER_TIMEOUT_LIMIT)
		ring->fill++;

	if (ring->fill == CONFIG_DEV_XFER_TIMEOUT_LIMIT &&
	    now - ring->ts[ring->idx] <= CONFIG_DEV_XFER_TIMEOUT_WINDOW) {
		error("too many frame transfer timeouts");
		disable_device();

		ring->idx = 0;
		ring->fill = 0;
	}
}

static void xfer_complete(struct libusb_transfer *xfer)
{
	typeof(ctx.xfer.buf) buf;
	unsigned int slot;

	switch (xfer->status) {
	case LIBUSB_TRANSFER_NO_DEVICE:
		error("device disconnected during frame transfer");
		disable_device();
		break;
	case LIBUSB_TRANSFER_TIMED_OUT:
		account_timeout(xfer->length, xfer->actual_length);
		break;
	case LIBUSB_TRANSFER_STALL:
		error("LCD endpoint stalled");
		disable_device();
	}

	buf = xfer->user_data;
	slot = buf - ctx.xfer.buf;

	ctx.xfer.used &= ~(UINT32_C(1) << slot);
	libusb_free_transfer(xfer);
}

static unsigned int alloc_xfer_slot(void)
{
	unsigned int idx;

	for (idx = 0; idx < bitsof(ctx.xfer.used); idx++) {
		uint32_t mask;

		mask = UINT32_C(1) << idx;
		if (!(ctx.xfer.used & mask)) {
			ctx.xfer.used |= mask;
			return idx;
		}
	}

	return -1;
}

int dev_submit_frame(const uint8_t *buf, size_t size)
{
	int err;
	unsigned int slot;
	struct libusb_transfer *xfer;

	xfer = libusb_alloc_transfer(0);
	if (!xfer) {
		error_libusb(LIBUSB_ERROR_NO_MEM,
			     "can't allocate USB transfer");
		return -1;
	}

	slot = alloc_xfer_slot();
	if (slot == -1) {
		libusb_free_transfer(xfer);
		return 1;
	}

	memcpy(ctx.xfer.buf[slot], buf, size);
	libusb_fill_bulk_transfer(xfer, ctx.dh, LCD_ENDPOINT,
				  ctx.xfer.buf[slot], size,
				  xfer_complete, &ctx.xfer.buf[slot],
				  CONFIG_DEV_XFER_TIMEOUT);

	err = libusb_submit_transfer(xfer);
	if (err) {
		error_libusb(err, "can't submit transfer");
		ctx.xfer.used &= ~(UINT32_C(1) << slot);
		libusb_free_transfer(xfer);
		return -1;
	}

	return 0;
}

static const char *get_vendor_id(void)
{
	static char buf[sizeof("0x3939")];

	snprintf(buf, sizeof(buf), "0x%04" PRIx16, ctx.dd.idVendor);
	return buf;
}

static const char *get_manufacturer(void)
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

static const char *get_product_id(void)
{
	static char buf[sizeof("0x3939")];

	snprintf(buf, sizeof(buf), "0x%04" PRIx16, ctx.dd.idProduct);
	return buf;
}

static const char *get_product(void)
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

static const char *get_device_version(void)
{
	uint8_t major = ctx.dd.bcdDevice >> 8;
	uint8_t minor = ctx.dd.bcdDevice & 0xff;
	static char buf[digitsof(major) + 1 + digitsof(minor) + 1];

	snprintf(buf, sizeof(buf), "%" PRIx16 ".%" PRIx16, major, minor);
	return buf;
}

static const char *get_serial_number(void)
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

static const char *get_usb_version(void)
{
	uint8_t major = ctx.dd.bcdUSB >> 8;
	uint8_t minor = ctx.dd.bcdUSB & 0xff;
	static char buf[digitsof(major) + 1 + digitsof(minor) + 1];

	snprintf(buf, sizeof(buf), "%" PRIx16 ".%" PRIx16, major, minor);
	return buf;
}

static const char *get_bus_number(void)
{
	uint8_t bus = libusb_get_bus_number(ctx.dev);
	static char buf[digitsof(bus) + 1];

	snprintf(buf, sizeof(buf), "%" PRIu8, bus);
	return buf;
}

static const char *get_port_path(void)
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

static const char *get_device_address(void)
{
	uint8_t addr = libusb_get_device_address(ctx.dev);
	static char buf[digitsof(addr) + 1];

	snprintf(buf, sizeof(buf), "%" PRIu8, addr);
	return buf;
}

static const char *get_device_speed(void)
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
	st->vendor_id = get_vendor_id();
	st->manufacturer = get_manufacturer();

	st->product_id = get_product_id();
	st->product = get_product();

	st->device_version = get_device_version();
	st->serial_number = get_serial_number();
	st->usb_version = get_usb_version();

	st->bus_number = get_bus_number();
	st->port_path = get_port_path();

	st->device_address = get_device_address();
	st->device_speed = get_device_speed();
}
