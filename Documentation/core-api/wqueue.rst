.. SPDX-License-Identifier: GPL-3.0-or-later

===========
Write Queue
===========

include/wqueue.h provides an asynchronous, single-producer write queue backed
by a fixed ring buffer and a worker thread.

Queueing and Fallback
=====================

The ring holds CONFIG_WQ_QUEUE_LEN slots of CONFIG_PR_BUF_SIZE bytes each.
wq_write() copies a write into the next free slot and wakes the worker through
a non-blocking pipe. The worker reads queued slots and writes them to their
target file descriptors.

wq_write() falls back to synchronous writes when the ring is full, a write
exceeds CONFIG_PR_BUF_SIZE bytes, or a pipe or write error marks the worker as
broken.

Lifecycle
=========

wq_init() allocates the ring, creates the notification pipe, and starts the
worker thread. wq_exit() stops the worker after draining all queued writes and
releases the pipe and ring.

The queue is single-producer and one-shot per process. wq_write() must be
called from a single thread, and wq_init() shouldn't be called again after
wq_exit().

API Reference
=============

.. kernel-doc:: /include/wqueue.h
