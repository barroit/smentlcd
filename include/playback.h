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

void playback_snapshot(const struct playback_frames *frames);

int playback_start(void);

int playback_pause(void);

int playback_resume(void);

#endif /* PLAYBACK_H */
