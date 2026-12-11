// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "playback.h"

#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "compiler.h"
#include "device.h"
#include "event.h"
#include "log.h"
#include "packet.h"
#include "xalloc.h"

#define PLAYBACK_LOADED  (1 << 0)
#define PLAYBACK_RUNNING (1 << 1)

struct playback_ctx {
	uint64_t state;

	uint8_t *buf;
	size_t nalloc;

	uint8_t *frames;
	size_t count;
	size_t *delays;

	uint8_t *frame;
	size_t idx;

	void *timer;
};

static struct playback_ctx ctx;

void playback_snapshot(const struct playback_frames *frames)
{
	size_t delays_len = sizeof(*ctx.delays) * frames->count;
	size_t frames_off = cc_align_up(delays_len, cc_alignof(max_align_t));

	playback_reset();

	ctx.nalloc = frames_off + frames->len;
	ctx.buf = xmmap(NULL, ctx.nalloc, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	ctx.delays = (size_t *)ctx.buf;
	ctx.frames = &ctx.buf[frames_off];
	ctx.count = frames->count;

	ctx.frame = ctx.frames;
	ctx.idx = 0;

	memcpy(ctx.buf, frames->delays, delays_len);
	memcpy(&ctx.buf[frames_off], frames->buf, frames->len);

	ctx.state = PLAYBACK_LOADED;
}

static int loop_frame(void)
{
	int err;
	size_t len;
	size_t delay;

	if (!dev_enabled()) {
		playback_pause();
		return 0;
	}

	len = packet_size(ctx.frame);
	delay = ctx.delays[ctx.idx];

	err = dev_submit_frame(ctx.frame, len);
	if (err < 0) {
		playback_pause();
		return 0;
	} else if (err) {
		warn("frame %zu dropped due to transfer buffer slot exhaustion",
		     ctx.idx);
	}

	ctx.idx++;
	if (ctx.idx == ctx.count) {
		ctx.idx = 0;
		ctx.frame = ctx.frames;
	} else {
		ctx.frame += len;
	}

	event_timer_advance(ctx.timer, delay);
	return 0;
}

void playback_start(void)
{
	if (ctx.state & PLAYBACK_LOADED) {
		playback_pause();

		ctx.idx = 0;
		ctx.frame = ctx.frames;

		playback_resume();
	}
}

void playback_pause(void)
{
	if (ctx.state & PLAYBACK_RUNNING) {
		event_timer_del(ctx.timer);
		free(ctx.timer);

		ctx.state &= ~PLAYBACK_RUNNING;
	}
}

void playback_resume(void)
{
	if ((ctx.state & PLAYBACK_LOADED) && !(ctx.state & PLAYBACK_RUNNING)) {
		ctx.timer = xmalloc(__event_source_nalloc);
		event_timer_add(ctx.timer, 0, loop_frame);

		ctx.state |= PLAYBACK_RUNNING;
	}
}

void playback_reset(void)
{
	if (ctx.state & PLAYBACK_LOADED) {
		playback_pause();

		munmap(ctx.buf, ctx.nalloc);
		ctx.state = 0;
	}
}
