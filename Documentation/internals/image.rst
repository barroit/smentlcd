.. SPDX-License-Identifier: GPL-3.0-or-later

================
Image Processing
================

include/image.h decodes input images in smentlcdctl and converts them into
BGR565 frame buffers for packet encoding.

All I/O, validation, and decoding failures are fatal.

Format Resolution
=================

image_load() reads type from struct image before loading. If type is
IMAGE_UNKNOWN, it matches the filename suffix case-insensitively against
``.png``, ``.jpeg``, ``.jpg``, and ``.gif``, then writes the result back to
type. Otherwise, image_load() decodes the file as the caller-specified format
and ignores the filename suffix.

Decoding and Conversion
=======================

Input files must be non-empty regular files. File size is limited to the range
of int by stb_image's memory loader. Decoded dimensions must match IMAGE_WIDTH
by IMAGE_HEIGHT.

PNG and JPEG files decode as a single frame paired with a long delay so the
playback loop can treat static and animated images uniformly. GIF files decode
all frames along with their per-frame millisecond delays.

Each frame is decoded as RGB888 pixels and converted to little-endian BGR565
within buf. Converted frames occupy IMAGE_SAMPLE_SIZE bytes each and are stored
contiguously.

API Reference
=============

.. kernel-doc:: /include/image.h
