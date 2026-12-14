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
registering any event sources. event_loop() enters the loop and blocks until
exit.

Event Types
===========

The event loop supports three event types:

deferred event
	A one-shot event scheduled with event_defer() to run on a later loop
	iteration.

timer event
	A one-shot CLOCK_MONOTONIC timer registered with event_timer_add().
	event_timer_advance() re-arms it from its previous expiry by a new
	interval, supporting variable delays.

FD event
	An event registered with event_fd_add() that monitors a file descriptor.

Event Source Storage
====================

Timer and FD events use caller-owned storage. Callers must provide a suitably
aligned buffer of __event_source_nalloc bytes and keep it alive until
event_timer_del() or event_fd_del() releases the source.

Deferred events don't use caller storage.

API Reference
=============

.. kernel-doc:: /include/event.h
