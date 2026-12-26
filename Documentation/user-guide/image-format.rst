.. SPDX-License-Identifier: GPL-3.0-or-later

=========================
Image Format Requirements
=========================

smentlcdctl validates and converts input images before sending them to the
daemon. Images that don't meet these requirements are rejected.

Supported Formats
=================

Three image formats are supported:

PNG
	Matched by .png suffix or forced with ``--png``.

JPEG
	Matched by .jpeg and .jpg suffixes or forced with ``--jpeg``.

GIF
	Matched by .gif suffix or forced with ``--gif``. Animated and static
	GIFs are both supported.

By default, ``smentlcdctl play`` infers the format case-insensitively from the
filename suffix. Passing ``--png``, ``--jpeg``, or ``--gif`` overrides suffix
detection, which allows loading files without a standard extension.

Dimensions and Size Limits
==========================

Images must be non-empty regular files with exact dimensions of 640 by 150
pixels. smentlcd doesn't scale, crop, or pad images to fit the display.

The display limits each packet's size. For PNG and JPEG images,
``smentlcdctl play`` splits oversized images into multiple partial-update
packets up to CONFIG_PKT_PARTIAL_MAX. For GIFs, ``smentlcdctl play`` rejects
any frame that exceeds the limit. Complex, noisy, or dithered images are more
likely to hit these limits. Reducing the color palette or disabling dithering
can help.

Color Conversion
================

Pixels are converted to 16-bit BGR565 (5 bits blue, 6 bits green, 5 bits red).
Alpha channels in PNG and GIF files are discarded without background
compositing.

Because color precision is reduced from 24-bit RGB to 16-bit BGR565, smooth
gradients may show banding on the display.

GIF Limitations
===============

Frames with zero or very short delays may outpace USB transfers and cause
playback to pause.

Some GIFs trigger USB transfer timeouts on the device even after
``smentlcdctl play`` accepts them. Repeated timeouts disable the device, and the
display may show static and stop responding to further transfers until
replugged. The exact cause on the device side isn't known.

.. tip::

	Re-encoding an affected GIF with magick(1) may help work around transfer
	timeouts and per-frame size rejections:

	.. code-block:: shell

		magick in.gif -coalesce -dither None -colors 64 out.gif

	In practice, both ``-coalesce`` and ``-colors`` are needed. Adjust
	``-colors`` if necessary. The resulting GIF file on disk can be larger
	than the original, but the device may accept it.
