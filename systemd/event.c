// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "event.h"

#include <poll.h>
#include <stddef.h>
#include <string.h>
#include <systemd/sd-event.h>

#include "calc.h"
#include "log.h"

struct event_ctx {
	struct sd_event *loop;
};

static struct event_ctx ctx;

const size_t __event_source_nalloc = sizeof(struct sd_event_source *);

void *__event_loop;

void event_init(void)
{
	int err;

	err = sd_event_default(&ctx.loop);
	if (err < 0)
		die_errno2(-err, "sd_event_default() failed");

	__event_loop = ctx.loop;
}

void event_loop(void)
{
	int ret;

	ret = sd_event_loop(ctx.loop);
	if (ret < 0)
		die_errno2(-ret, "sd_event_loop() failed");
}

static int defer_cb(sd_event_source *src, void *userdata)
{
	void (*fn)(void) = userdata;

	fn();

	sd_event_source_unref(src);
	return 0;
}

int event_defer(void (*cb)(void))
{
	int err;
	struct sd_event_source *src;

	err = sd_event_add_defer(ctx.loop, &src, defer_cb, cb);
	if (err < 0) {
		error_errno2(-err, "can't schedule event");
		return -1;
	}

	return 0;
}

static int timer_cb(sd_event_source *src, uint64_t usec, void *userdata)
{
	int (*fn)(void) = userdata;

	return fn();
}

int event_timer_add(void *__src, uint64_t msec, int (*cb)(void))
{
	int err;
	uint64_t usec = mult_or_die(UINT64_C(1000), msec);
	struct sd_event_source *src;

	err = sd_event_add_time_relative(ctx.loop, &src, CLOCK_MONOTONIC,
					 usec, 1, timer_cb, cb);
	if (err < 0) {
		error_errno2(-err, "can't schedule event");
		return -1;
	}

	memcpy(__src, &src, sizeof(src));
	return 0;
}

int event_timer_advance(void *__src, uint64_t msec)
{
	int err;
	uint64_t prev;
	uint64_t next;
	uint64_t usec = mult_or_die(UINT64_C(1000), msec);
	struct sd_event_source *src = *(struct sd_event_source **)__src;

	err = sd_event_source_get_time(src, &prev);
	if (err < 0) {
		error_errno2(-err, "can't retrieve previous delay from timer");
		return -1;
	}

	next = add_or_die(prev, usec);
	err = sd_event_source_set_time(src, next);
	if (err < 0) {
		error_errno2(-err, "can't reschedule timer");
		return -1;
	}

	err = sd_event_source_set_enabled(src, SD_EVENT_ONESHOT);
	if (err < 0) {
		error_errno2(-err, "can't enable timer for next timeout");
		return -1;
	}

	return 0;
}

void event_timer_del(void *src)
{
	sd_event_source_disable_unref(*(struct sd_event_source **)src);
}

static int io_cb(sd_event_source *src, int fd, uint32_t revents, void *userdata)
{
	int (*fn)(void) = userdata;

	return fn();
}

int event_fd_add(void *__src, int fd, short events, int (*cb)(void))
{
	int err;
	struct sd_event_source *src;
	uint32_t sd_events = 0;

	if (events & POLLIN)
		sd_events |= EPOLLIN;

	if (events & POLLOUT)
		sd_events |= EPOLLOUT;

	err = sd_event_add_io(ctx.loop, &src, fd, sd_events, io_cb, cb);
	if (err) {
		error_errno2(-err, "can't add fd %d as I/O event source", fd);
		return -1;
	}

	memcpy(__src, &src, sizeof(src));
	return 0;
}

void event_fd_del(void *src)
{
	sd_event_source_unref(*(struct sd_event_source **)src);
}
