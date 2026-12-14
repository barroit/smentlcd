.. SPDX-License-Identifier: GPL-3.0-or-later

====================
Varlink IPC Protocol
====================

This document specifies the Varlink protocol between smentlcdctl and smentlcdd.

Transport
=========

Communication runs over a Unix stream socket using Varlink with file descriptor
passing enabled on the server:

Socket path
	``$XDG_RUNTIME_DIR/smentlcd.sock``.

Activation
	Provided by systemd(1) socket activation via systemd/smentlcd.socket
	with ``FileDescriptorName = varlink``.

Interface
	sh.barroit.smentlcd.

Interface Definition
====================

.. code-block:: text

	interface sh.barroit.smentlcd

	method Play(len: int, count: int, delays: []int) -> ()

	method Pause() -> ()

	method Resume() -> ()

	method Restart() -> ()

	method Stat() -> (
		vendor_id: string,
		manufacturer: ?string,
		product_id: string,
		product: ?string,
		device_version: string,
		serial_number: ?string,
		usb_version: string,
		bus_number: string,
		port_path: string,
		device_address: string,
		device_speed: ?string
	)

	method Recover() -> ()

	error Failure(type: int, message: string)

The interface is shown in the Varlink IDL syntax.

Methods
=======

Play
----

sh.barroit.smentlcd.Play loads a sequence of encoded frames and starts playback
from the first frame, replacing any previously loaded playback.

Parameters:

len
	Total byte length of the packets in the passed file descriptor.

count
	Number of encoded frames.

delays
	Array of ``count`` per-frame display durations in milliseconds.

The call must pass one file descriptor at index 0 alongside the request. The
file descriptor backs a buffer of ``len`` bytes containing ``count`` consecutive
USB LCD packets (see :doc:`usb-lcd`).

Pause, Resume, and Restart
--------------------------

These methods take no parameters and return an empty reply:

sh.barroit.smentlcd.Pause
	Pauses active playback.

sh.barroit.smentlcd.Resume
	Resumes paused playback from the current frame.

sh.barroit.smentlcd.Restart
	Restarts loaded playback from the first frame, whether running or
	paused.

Stat
----

sh.barroit.smentlcd.Stat takes no parameters and returns formatted strings
describing the active USB device:

vendor_id
	Hexadecimal USB vendor ID.

manufacturer
	Manufacturer string descriptor (nullable).

product_id
	Hexadecimal USB product ID.

product
	Product string descriptor (nullable).

device_version
	Device release version.

serial_number
	Serial number string descriptor (nullable).

usb_version
	USB specification version.

bus_number
	USB bus number.

port_path
	USB port path from the root hub.

device_address
	USB device address on the bus.

device_speed
	Negotiated link speed (nullable).

The server omits nullable fields from the reply when unavailable.

Recover
-------

sh.barroit.smentlcd.Recover takes no parameters and returns an empty reply. It
re-enables a connected but disabled USB device. The request is rejected if
transfers are still in flight.

Errors
======

Domain failures return sh.barroit.smentlcd.Failure with two fields:

type
	Integer severity code (defined in enum ipc_failure_type):

	IPC_FAIL_WARN
		Harmless or redundant state mismatch, such as pausing
		already-paused playback or resuming already-running playback.

	IPC_FAIL_ERROR
		The requested operation can't be performed in the current
		runtime state, such as when the device is unavailable or no
		playback is loaded.

	IPC_FAIL_FATAL
		Protocol or request error, such as a missing file descriptor or
		malformed parameters.

message
	Human-readable diagnostic string.
