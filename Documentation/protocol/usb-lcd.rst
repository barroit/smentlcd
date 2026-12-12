.. SPDX-License-Identifier: GPL-3.0-or-later

================
USB LCD Protocol
================

This document specifies the reverse-engineered USB wire protocol used to update
the SpaceMouse Enterprise LCD.

USB Transport
=============

The LCD is exposed as a USB bulk endpoint on the SpaceMouse Enterprise:

Vendor ID
	0x256f.

Product ID
	0xc633.

Interface
	Interface 0. Input handling lives on a separate interface that spacenavd
	uses, so claiming only interface 0 allows smentlcd and spacenavd to
	coexist.

Endpoint
	Bulk OUT endpoint 0x01.

Pixel Format
============

Uncompressed frame buffers are 640 by 150 pixels in row-major order, totaling
96000 pixels (192000 bytes).

Each pixel is a 16-bit little-endian BGR565 value:

Bits 15..11
	5-bit blue channel.

Bits 10..5
	6-bit green channel.

Bits 4..0
	5-bit red channel.

Packet Format
=============

A packet consists of a 512-byte header followed immediately by a compressed
payload of up to 65535 bytes. Total packet size is at most 66047 bytes.

Header Layout
-------------

The header layout below is based on reverse engineering by SpaceLCD_. All
unspecified bytes in the 512-byte header are 0x00:

0x00
	Update mode:

	0x11
		Full replacement. Overwrites the entire frame buffer.

	0x18
		Partial update. Zero pixels retain existing screen content;
		non-zero pixels overwrite it.

0x01
	Unknown; always 0x0f.

0x02..0x03
	Compressed payload length in bytes, excluding the 512-byte header.
	Stored as an unsigned 16-bit little-endian integer.

0x0c..0x0f
	Unknown; observed values depend on the update mode:

	Full replacement
		0x00 0x3f 0x01 0xef

	Partial update
		0x00 0x00 0x00 0x0f

smentlcd currently emits only full-replacement packets (mode 0x11).

Payload Compression
-------------------

The payload is a raw DEFLATE stream (RFC 1951) compressing the 192000-byte
BGR565 frame buffer.

The compressed size can't exceed 65535 bytes because the header stores the
length in a 16-bit field.

.. TODO: Test the actual payload size threshold. Large compressed payloads
   (such as below maximum compression) can wedge the LCD into an unrecoverable
   state where libusb reports transfer timeouts indefinitely.

The device firmware requires fixed Huffman DEFLATE blocks. Because libdeflate
otherwise selects dynamic Huffman or uncompressed blocks when smaller,
patch/use_fixed_huffman forces it to emit fixed Huffman blocks.

.. _SpaceLCD: https://github.com/TheHoodedFoot/SpaceLCD
