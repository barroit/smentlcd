.. SPDX-License-Identifier: GPL-3.0-or-later

=====================
USB Device Management
=====================

include/device.h manages USB communication with the SpaceMouse Enterprise LCD.

Event Loop Integration
======================

libusb runs on the daemon event loop, so dev_init() must be called after
event_init().

libusb timeout handling relies on poll file descriptors signaling timeouts. Lack
of this feature or libusb setup failure is fatal.

Device Lifecycle
================

Hotplug monitoring tracks the single SpaceMouse Enterprise LCD (see
:doc:`../protocol/usb-lcd`), including one already connected at startup.
Additional arrivals while a device is plugged in are ignored.

Only the LCD interface is claimed for output, leaving the input interface free
for spacenavd.

Interface claiming is deferred out of the hotplug arrival callback because
libusb forbids most device-handle operations in callback context (see `libusb
hotplug`_). The device becomes enabled once interface 0 is claimed; open
failures leave it unplugged, while claim failures leave it plugged and disabled.

On disconnect, the device enters a closing state. Closing the device handle is
deferred until all in-flight transfers complete.

Arrival during cleanup is fatal.

Frame Transfers
===============

dev_submit_frame() submits asynchronous bulk transfers to the LCD endpoint with
timeout CONFIG_DEV_XFER_TIMEOUT milliseconds.

Transfers draw from a fixed pool of 32 buffers. Frame data is copied into a pool
slot before returning because the playback snapshot may be replaced while
transfers are still in flight.

A disconnect or endpoint stall during a transfer disables the device. Transfer
timeouts are tracked in a sliding window; reaching CONFIG_DEV_XFER_TIMEOUT_LIMIT
timeouts within CONFIG_DEV_XFER_TIMEOUT_WINDOW milliseconds also disables the
device.

A connected but disabled device can be re-enabled through dev_recover().

API Reference
=============

.. kernel-doc:: /include/device.h

.. _libusb hotplug:
   https://libusb.sourceforge.io/api-1.0/libusb_hotplug.html
