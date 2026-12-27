.. SPDX-License-Identifier: GPL-3.0-or-later

===========
Write Queue
===========

include/wqueue.h provides an asynchronous, single-producer write queue backed
by a fixed ring buffer and a worker thread.

Queueing
========

The ring holds CONFIG_WQ_QUEUE_LEN slots of CONFIG_PR_BUF_SIZE bytes each.
wq_write() copies a write into the next free slot and wakes the worker through
a non-blocking pipe. The worker reads queued slots and writes them to their
target file descriptors.

Lifecycle
=========

wq_init() allocates the ring, creates the notification pipe, and starts the
worker thread. It must only be called once. wq_exit() stops the worker (draining
queued writes unless the worker stopped on error) and releases the pipe and
ring.

API Reference
=============

.. kernel-doc:: /include/wqueue.h
