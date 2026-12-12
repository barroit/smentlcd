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

int playback_loaded(void)
{
	return ctx.state & PLAYBACK_LOADED;
}

int playback_running(void)
{
	return ctx.state & PLAYBACK_RUNNING;
}

void playback_snapshot(const struct playback_frames *frames)
{
	size_t delays_len = sizeof(*ctx.delays) * frames->count;
	size_t frames_off = cc_align_up(delays_len, cc_alignof(max_align_t));

	if (ctx.state & PLAYBACK_LOADED) {
		if (playback_running())
			playback_pause();

		munmap(ctx.buf, ctx.nalloc);
	}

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

static inline size_t prev_frame_idx(void)
{
	return (ctx.idx ?: ctx.count) - 1;
}

static int loop_frame(void)
{
	int err;
	size_t len;
	size_t delay;

	len = packet_size(ctx.frame);
	delay = ctx.delays[ctx.idx];

	if (dev_enabled())
		err = dev_submit_frame(ctx.frame, len);
	else
		err = -1;

	ctx.idx++;
	if (ctx.idx == ctx.count) {
		ctx.idx = 0;
		ctx.frame = ctx.frames;
	} else {
		ctx.frame += len;
	}

	if (err < 0) {
		playback_pause();
		return 0;
	} else if (err) {
		warn("frame %zu dropped due to transfer buffer exhaustion",
		     prev_frame_idx());
	}

	event_timer_advance(ctx.timer, delay);
	return 0;
}

void playback_start(void)
{
	if (playback_running())
		playback_pause();

	ctx.idx = 0;
	ctx.frame = ctx.frames;

	playback_resume();
}

static void rewind_frame(void)
{
	size_t prev_idx = prev_frame_idx();
	uint8_t *prev_frame = ctx.frames;
	size_t idx;

	for (idx = 0; idx < prev_idx; idx++)
		prev_frame += packet_size(prev_frame);

	ctx.idx = prev_idx;
	ctx.frame = prev_frame;
}

void playback_pause(void)
{
	event_timer_del(ctx.timer);
	free(ctx.timer);

	rewind_frame();
	ctx.state &= ~PLAYBACK_RUNNING;
}

void playback_resume(void)
{
	ctx.timer = xmalloc(__event_source_nalloc);
	event_timer_add(ctx.timer, 0, loop_frame);

	ctx.state |= PLAYBACK_RUNNING;
}
