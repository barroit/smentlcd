.. SPDX-License-Identifier: GPL-3.0-or-later

====================
Non-Blocking Logging
====================

include/log_nb.h provides a non-blocking logging backend using a ring buffer and
a worker thread.

Logging
=======

Messages are queued in a ring buffer and processed asynchronously by a worker.

When the ring buffer is full, the backend falls back to synchronous output and
wakes the worker.

Automatic commit notifies the worker when messages are queued. It is enabled by
default and controlled through log_nb_auto_commit(). When disabled,
log_nb_wake_up() notifies the worker explicitly.

Initialization
==============

log_nb_init() allocates the ring buffer, initializes the eventfd, and starts the
worker thread. log_nb_activate() routes logging output through the backend and
installs the termination handler.

log_nb_deactivate() restores the default logging handler and clears the
termination handler without stopping the worker thread.

Worker or notification failures deactivate the backend and restore the default
logging handler.

Signal Handling
===============

log_nb_catch_signal() blocks SIGTERM and starts a thread that waits for the
signal. When received, the thread invokes the termination handler and exits the
process.

The termination handler wakes the worker, waits for it to drain pending
messages, and joins the worker thread.

log_nb_restore_signal() cancels and joins the waiting thread. It does not
restore the previous signal mask.

Backend State
=============

.. c:var:: int log_nb_enabled

   Nonzero when the non-blocking logging backend is active.

API Reference
=============

.. kernel-doc:: /include/log_nb.h
