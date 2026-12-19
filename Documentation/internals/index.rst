.. SPDX-License-Identifier: GPL-3.0-or-later

======================
The smentlcd Internals
======================

smentlcd is split into two executables: the smentlcdd daemon and the smentlcdctl
controller. Image decoding, pixel conversion, and compression run in smentlcdctl
so smentlcdd stays focused on USB I/O, playback scheduling, and IPC request
handling.

Data Flow
=========

For playback, smentlcdctl decodes the input image, converts pixels to BGR565,
and encodes the frames into USB LCD packets. It passes the encoded buffer to
smentlcdd via a file descriptor over IPC. The daemon snapshots the frames into
private storage and submits them asynchronously on a timer. Playback control
requests pause, resume, or restart the loaded snapshot.

For status queries, smentlcdctl sends a status request over IPC and smentlcdd
replies with formatted USB identity, topology, and link fields from the enabled
device. For recovery, smentlcdctl requests re-enabling a connected but disabled
device.

Runtime Model
=============

smentlcdctl is short-lived and terminates via die() on fatal errors. smentlcdd
is a long-lived systemd(1) service. It routes output through the asynchronous
write queue (see :doc:`../core-api/wqueue`) and returns IPC errors instead of
calling die() for non-fatal request failures.

Platform-independent subsystems live under lib/, while backends built on
systemd(1) (event loop, Varlink IPC, and checked libsystemd wrappers) live
under systemd/. Headers in include/ define the boundary between them.

Daemon
======

Event loop, USB device management, and frame playback scheduling.

.. toctree::
   :maxdepth: 1

   event
   device
   playback

Controller
==========

Image decoding, pixel conversion, and packet encoding.

.. toctree::
   :maxdepth: 1

   image
   packet

IPC
===

Client and daemon Varlink communication layer.

.. toctree::
   :maxdepth: 1

   ipc

Systemd
=======

Checked wrappers around libsystemd APIs.

.. toctree::
   :maxdepth: 1

   xsystemd
