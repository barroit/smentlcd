// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "event.h"

#include <assert.h>
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <systemd/sd-event.h>

#include "calc.h"
#include "xsystemd.h"

struct event_ctx {
	struct sd_event *loop;
};

static struct event_ctx ctx;

const size_t __event_source_nalloc = sizeof(struct sd_event_source *);

void *__event_loop;

void event_init(void)
{
	sigset_t mask;
	int err;

	sigemptyset(&mask);
	sigaddset(&mask, SIGTERM);

	err = sigprocmask(SIG_BLOCK, &mask, NULL);
	assert(!err);

	xsd_ev_default(&ctx.loop);
	xsd_ev_add_signal(ctx.loop, SIGTERM);

	__event_loop = ctx.loop;
}

void event_loop(void)
{
	xsd_ev_loop(ctx.loop);
}

static int defer_cb(sd_event_source *src, void *userdata)
{
	void (*fn)(void) = userdata;

	fn();

	sd_event_source_unref(src);
	return 0;
}

void event_defer(void (*cb)(void))
{
	struct sd_event_source *src;

	xsd_ev_add_defer(ctx.loop, &src, defer_cb, cb);
}

static int timer_cb(sd_event_source *src, uint64_t usec, void *userdata)
{
	int (*fn)(void) = userdata;

	return fn();
}

void event_timer_add(void *__src, uint64_t msec, int (*cb)(void))
{
	uint64_t usec = mult_or_die(UINT64_C(1000), msec);
	struct sd_event_source *src;

	xsd_ev_add_timer(ctx.loop, &src, CLOCK_MONOTONIC, usec, 1, timer_cb,
			 cb);

	memcpy(__src, &src, sizeof(src));
}

void event_timer_advance(void *__src, uint64_t msec)
{
	uint64_t prev;
	uint64_t next;
	uint64_t usec = mult_or_die(UINT64_C(1000), msec);
	struct sd_event_source *src = *(struct sd_event_source **)__src;

	xsd_ev_src_get_time(src, &prev);

	next = add_or_die(prev, usec);
	xsd_ev_src_set_time(src, next);

	xsd_ev_src_set_enabled(src, SD_EVENT_ONESHOT);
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

void event_fd_add(void *__src, int fd, short events, int (*cb)(void))
{
	struct sd_event_source *src;
	uint32_t sd_events = 0;

	if (events & POLLIN)
		sd_events |= EPOLLIN;

	if (events & POLLOUT)
		sd_events |= EPOLLOUT;

	xsd_ev_add_io(ctx.loop, &src, fd, sd_events, io_cb, cb);

	memcpy(__src, &src, sizeof(src));
}

void event_fd_del(void *src)
{
	sd_event_source_unref(*(struct sd_event_source **)src);
}
