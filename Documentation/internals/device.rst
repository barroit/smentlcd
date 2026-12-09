.. SPDX-License-Identifier: GPL-3.0-or-later

=====================
USB Device Management
=====================

include/device.h manages USB communication with the SpaceMouse Enterprise LCD.

Event Loop Integration
======================

libusb runs on the daemon event loop, so dev_init() must be called after
event_init().

libusb timeout handling relies on poll file descriptors signaling timeouts.
If this isn't supported or if libusb setup fails, the process terminates.

Device Lifecycle
================

Hotplug monitoring tracks a single device matching CONFIG_DEVICE_VID and
CONFIG_DEVICE_PID, including one already connected at startup. Additional
arrivals while a device is plugged in are ignored.

Only USB interface 0 is claimed for LCD output, leaving the input interface free
for spacenavd.

Interface claiming is deferred out of the hotplug arrival callback because
libusb forbids most device-handle operations in callback context (see `libusb
hotplug`_). The device becomes enabled once interface 0 is claimed; open or
claim failures leave it disabled.

On disconnect, the device enters a closing state. Closing the device handle is
deferred until all in-flight transfers complete.

If a device arrives before cleanup finishes, or if deferred cleanup can't be
scheduled, the process terminates.

Frame Transfers
===============

dev_submit_frame() submits asynchronous bulk transfers to
CONFIG_DEVICE_LCD_ENDPOINT with timeout CONFIG_DEVICE_TRANSFER_TIMEOUT.

Transfers draw from a fixed pool of 32 buffers. Frame data is copied into a pool
slot before returning because the playback snapshot may be replaced while
transfers are still in flight.

API Reference
=============

.. kernel-doc:: /include/device.h

.. _libusb hotplug:
   https://libusb.sourceforge.io/api-1.0/libusb_hotplug.html
