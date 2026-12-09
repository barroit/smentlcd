/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef EVENT_H
#define EVENT_H

#include <stddef.h>
#include <stdint.h>

extern const size_t __event_source_nalloc;

extern void *__event_loop;

/**
 * event_init() - Initialize the daemon event loop.
 */
void event_init(void);

/**
 * event_loop() - Run the daemon event loop.
 *
 * Blocks until the loop exits.
 */
void event_loop(void);

/**
 * event_defer() - Schedule a one-shot deferred callback.
 * @cb: Callback to invoke on a later loop iteration.
 *
 * Return: Zero on success, or -1 on failure.
 */
int event_defer(void (*cb)(void));

/**
 * event_timer_add() - Register a one-shot monotonic timer.
 * @src: Caller-allocated event source storage.
 * @msec: Initial delay in milliseconds.
 * @cb: Callback to invoke when the timer expires.
 *
 * Return: Zero on success, or -1 on failure.
 */
int event_timer_add(void *src, uint64_t msec, int (*cb)(void));

/**
 * event_timer_advance() - Advance and re-arm a timer from its previous expiry.
 * @src: Event source initialized by event_timer_add().
 * @msec: Interval in milliseconds to add to the previous expiry time.
 *
 * Return: Zero on success, or -1 on failure.
 */
int event_timer_advance(void *src, uint64_t msec);

/**
 * event_timer_del() - Disable and release a timer event source.
 * @src: Event source initialized by event_timer_add().
 */
void event_timer_del(void *src);

/**
 * event_fd_add() - Register a file descriptor I/O event source.
 * @src: Caller-allocated event source storage.
 * @fd: File descriptor to monitor.
 * @events: Readiness mask of %POLLIN and %POLLOUT flags.
 * @cb: Callback to invoke when @fd becomes ready.
 *
 * Return: Zero on success, or -1 on failure.
 */
int event_fd_add(void *src, int fd, short events, int (*cb)(void));

/**
 * event_fd_del() - Release a file descriptor I/O event source.
 * @src: Event source initialized by event_fd_add().
 */
void event_fd_del(void *src);

#endif /* EVENT_H */
