/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef WQUEUE_H
#define WQUEUE_H

#include <stddef.h>

/**
 * wq_init() - Initialize the asynchronous write queue and start its worker.
 *
 * Context: May only be called once.
 *
 * Return: Zero on success, or -1 on failure.
 */
int wq_init(void);

/**
 * wq_write() - Queue a non-blocking write to a file descriptor.
 * @fd: Target file descriptor.
 * @buf: Data buffer to write.
 * @len: Number of bytes to write.
 *
 * Falls back to a synchronous write if the queue is full, @len exceeds the
 * per-entry buffer limit, or the worker has stopped on error.
 *
 * Context: Must be called from a single thread.
 */
void wq_write(int fd, const void *buf, size_t len);

/**
 * wq_exit() - Drain pending writes, stop the worker, and release resources.
 *
 * The caller must ensure the queue was initialized with wq_init().
 *
 * Context: May sleep while joining the worker thread.
 */
void wq_exit(void);

#endif /* WQUEUE_H */
