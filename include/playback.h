/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef PLAYBACK_H
#define PLAYBACK_H

#include <stddef.h>
#include <stdint.h>

struct playback_frames {
	const uint8_t *buf;
	size_t len;

	size_t count;
	const size_t *delays;
};

int playback_loaded(void);

int playback_running(void);

void playback_snapshot(const struct playback_frames *frames);

void playback_start(void);

void playback_pause(void);

void playback_resume(void);

#endif /* PLAYBACK_H */
