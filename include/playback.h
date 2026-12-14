/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef PLAYBACK_H
#define PLAYBACK_H

#include <stddef.h>
#include <stdint.h>

#define PLAYBACK_LOADED  (1 << 0)
#define PLAYBACK_RUNNING (1 << 1)

extern const uint64_t *__playback_state;

/**
 * macro playback_loaded - Check whether a playback snapshot is loaded.
 *
 * Return: Nonzero if loaded, zero otherwise.
 */
#define playback_loaded (*__playback_state & PLAYBACK_LOADED)

/**
 * macro playback_running - Check whether playback is currently running.
 *
 * Return: Nonzero if running, zero otherwise.
 */
#define playback_running (*__playback_state & PLAYBACK_RUNNING)

/**
 * struct playback_frames - Encoded frames and timing metadata.
 * @buf: Packed buffer of encoded LCD frames.
 * @len: Total byte length of @buf.
 * @count: Number of encoded frames.
 * @delays: Per-frame display durations in milliseconds.
 */
struct playback_frames {
	const uint8_t *buf;
	size_t len;

	size_t count;
	const size_t *delays;
};

/**
 * playback_snapshot() - Load a copy of encoded frames for playback.
 * @frames: Encoded frames to load.
 *
 * Replaces any existing snapshot and leaves playback paused.
 */
void playback_snapshot(const struct playback_frames *frames);

/**
 * playback_start() - Start or restart playback from the first frame.
 *
 * The caller must ensure a snapshot is loaded and the device is enabled.
 */
void playback_start(void);

/**
 * playback_pause() - Pause active playback at the current frame.
 *
 * The caller must ensure playback is running.
 */
void playback_pause(void);

/**
 * playback_resume() - Resume paused playback from the current frame.
 *
 * The caller must ensure a snapshot is loaded, playback isn't running, and the
 * device is enabled.
 */
void playback_resume(void);

#endif /* PLAYBACK_H */
