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

void event_init(void);

void event_loop(void);

int event_defer(void (*cb)(void));

int event_timer_add(void **timer, uint64_t msec, int (*cb)(void));

int event_timer_advance(void *timer, uint64_t msec);

void event_timer_del(void *timer);

int event_fd_add(void *src, int fd, short events, int (*cb)(void));

void event_fd_del(void *src);

#endif /* EVENT_H */
