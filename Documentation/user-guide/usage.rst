.. SPDX-License-Identifier: GPL-3.0-or-later

==================
Operating smentlcd
==================

This document covers controlling the SpaceMouse Enterprise LCD with smentlcdctl
and managing the smentlcdd systemd(1) user service.

smentlcdctl and all subcommands accept ``-h`` and ``--help`` to print usage
information.

Playback Commands
=================

``smentlcdctl play [--png | --jpeg | --gif] <filename>``
	Loads an image or GIF and starts playback from the first frame. The
	format is inferred from the filename suffix unless forced with
	``--png``, ``--jpeg``, or ``--gif``. See :doc:`image-format` for
	supported formats and limits.

``smentlcdctl pause``
	Pauses active playback and leaves the last rendered frame on the LCD.

``smentlcdctl resume``
	Resumes paused playback from the current frame.

``smentlcdctl restart``
	Restarts the playback from the first frame.

Play a static image or GIF:

.. code-block:: shell

	smentlcdctl play banner.png
	smentlcdctl play animation.gif

Force the format when a file has no standard extension:

.. code-block:: shell

	smentlcdctl play --png /tmp/frame_data

Control an active animation:

.. code-block:: shell

	smentlcdctl pause
	smentlcdctl resume
	smentlcdctl restart

Status and Version Commands
===========================

``smentlcdctl stat``
	Fetches and prints the device information.

``smentlcdctl recover``
	Re-enables a connected device after it has been disabled.

``smentlcdctl version``
	Prints the smentlcd version.

All commands except ``smentlcdctl version`` connect to smentlcdd. Playback
commands and ``smentlcdctl stat`` require the device to be connected and
enabled; ``smentlcdctl recover`` requires it to be connected and disabled.

Device Reconnection and Recovery
================================

smentlcdd stays running if the device is unplugged and detects it again
automatically when plugged back in. The display isn't restored on its own after
reconnecting. Run ``smentlcdctl restart`` to show the loaded image or GIF again,
``smentlcdctl resume`` to continue a paused animation, or ``smentlcdctl play``
to load a new file.

Repeated transfer errors or timeouts disable the device. Run
``smentlcdctl recover`` to re-enable it without replugging. If recovery fails
or the display stays unresponsive, unplug and replug the device before running
smentlcdctl again.

Managing the Daemon
===================

smentlcdd runs as a systemd(1) user service (smentlcd.service) activated on
demand by smentlcd.socket. ``smentlcdd start`` requires a systemd(1) invocation
context and refuses to run directly from a shell. ``smentlcdd version`` prints
the daemon version directly.

Check socket and service status with systemctl(1):

.. code-block:: shell

	systemctl --user status smentlcd.socket smentlcd.service

Stop the daemon:

.. code-block:: shell

	systemctl --user stop smentlcd.service

While smentlcd.socket remains active, the next smentlcdctl invocation starts
smentlcd.service again automatically.

Restart the daemon:

.. code-block:: shell

	systemctl --user restart smentlcd.service

Inspect daemon logs with journalctl(1):

.. code-block:: shell

	journalctl --user --unit smentlcd.service
	journalctl --user --follow --unit smentlcd.service

/etc/udev/rules.d/39-smentlcd.rules grants the ``smentlcd`` group read and write
access to the USB device (see :doc:`installation` for setup).

.. hint::

	If the daemon logs permission errors when opening the device, confirm
	that your user belongs to the ``smentlcd`` group and replug the device.
