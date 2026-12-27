.. SPDX-License-Identifier: GPL-3.0-or-later

==========
Event Loop
==========

include/event.h provides the daemon event loop abstraction backed by
sd-event(3).

All sd-event(3) failures and timer duration overflows are fatal.

Loop Lifecycle
==============

event_init() creates the daemon event loop, blocks SIGTERM, and registers a
SIGTERM handler so event_loop() returns on termination. It must be called before
registering any event sources.

Event Types
===========

The event loop supports deferred callbacks, one-shot CLOCK_MONOTONIC timers, and
file descriptor I/O events.

Event Source Storage
====================

Timer and FD events use caller-owned storage. Callers must provide a suitably
aligned buffer of __event_source_nalloc bytes and keep it alive until
event_timer_del() or event_fd_del() releases the source.

API Reference
=============

.. kernel-doc:: /include/event.h
