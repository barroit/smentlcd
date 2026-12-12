.. SPDX-License-Identifier: GPL-3.0-or-later

==============
Frame Playback
==============

include/playback.h manages the daemon's loaded frame snapshot and timer-driven
playback loop.

Allocation failures are fatal.

Snapshot Storage
================

playback_snapshot() copies frame delays and encoded frames into private storage,
decoupling playback from the IPC transport lifecycle (see :doc:`ipc`).

Playback State
==============

Playback tracks two state flags: loaded (playback_loaded()) and running
(playback_running()). Callers enforce preconditions through these predicates and
dev_enabled(), keeping playback's internal state management minimal.

Playback Loop
=============

Starting or resuming playback schedules a timer. On each expiration, the current
frame is submitted asynchronously to the device, and the frame cursor moves to
the next frame, wrapping to the first after the last. The timer is then re-armed
for the submitted frame's delay.

If all transfer buffer slots are busy, the frame is dropped with a warning and
playback continues. If the device is disabled or frame submission fails,
playback pauses while keeping the snapshot loaded at the current frame.

API Reference
=============

.. kernel-doc:: /include/playback.h
