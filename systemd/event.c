// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "event.h"

#include <poll.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <systemd/sd-event.h>

#include "list.h"
#include "log.h"

struct event_ctx {
	struct sd_event *event;
};

int dev_wake_libusb(void);

static struct event_ctx ctx;

const size_t event_src_size = sizeof(struct sd_event_source *);

void event_init(void)
{
	int err;

	err = sd_event_default(&ctx.event);
	if (err < 0)
		die_errno2(-err, "sd_event_default() failed");
}

void *event_current(void)
{
	return ctx.event;
}

void event_start_loop(void)
{
	int ret;

	ret = sd_event_loop(ctx.event);
	if (ret < 0)
		die_errno2(-ret, "sd_event_loop() failed");
}

static int handle_once(sd_event_source *src, void *userdata)
{
	((event_once_fn)userdata)();
	sd_event_source_unref(src);
	return 0;
}

int event_sched_once(event_once_fn handler)
{
	int err;
	struct sd_event_source *src;

	err = sd_event_add_defer(ctx.event, &src, handle_once, handler);
	if (err < 0) {
		error_errno2(-err, "can't schedule event");
		return -1;
	}

	return 0;
}

static int handle_timeout(sd_event_source *src, uint64_t usec, void *userdata)
{
	return ((event_timeout_fn)userdata)();
}

int event_sched_timeout(void **timer, uint64_t msec, event_timeout_fn handler)
{
	int err;
	sd_event_source *src;

	err = sd_event_add_time_relative(ctx.event, &src, CLOCK_MONOTONIC,
					 msec * 1000, 1, handle_timeout,
					 handler);
	if (err < 0) {
		error_errno2(-err, "can't schedule event");
		return -1;
	}

	*timer = src;
	return 0;
}

int event_resched_timeout(void *timer, uint64_t msec)
{
	int err;
	uint64_t prev;

	err = sd_event_source_get_time(timer, &prev);
	if (err < 0) {
		error_errno2(-err, "can't retrieve previous delay from timer");
		return -1;
	}

	err = sd_event_source_set_time(timer, prev + msec * 1000);
	if (err < 0) {
		error_errno2(-err, "can't reschedule timer");
		return -1;
	}

	err = sd_event_source_set_enabled(timer, SD_EVENT_ONESHOT);
	if (err < 0) {
		error_errno2(-err, "can't enable timer for next timeout");
		return -1;
	}

	return 0;
}

void event_destroy_timeout(void *timer)
{
	sd_event_source_disable_unref(timer);
}

static int handle_event_io(sd_event_source *src, int fd, uint32_t revents,
			   void *userdata)
{
	return dev_wake_libusb();
}

int event_watch_pollfd(void *__src, int fd, short events)
{
	int err;
	struct sd_event_source *src;
	uint32_t sd_events = 0;

	if (events & POLLIN)
		sd_events |= EPOLLIN;

	if (events & POLLOUT)
		sd_events |= EPOLLOUT;

	err = sd_event_add_io(ctx.event, &src, fd, sd_events, handle_event_io,
			      NULL);
	if (err) {
		error_errno2(-err,
			     "unable to add libusb pollfd %d as I/O event source",
			     fd);
		return -1;
	}

	memcpy(__src, &src, event_src_size);
	return 0;
}

void event_unwatch_pollfd(void *src)
{
	sd_event_source_unref(*(struct sd_event_source **)src);
}
