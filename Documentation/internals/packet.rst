.. SPDX-License-Identifier: GPL-3.0-or-later

===============
Packet Encoding
===============

include/packet.h encodes BGR565 frames into a packed stream of LCD packets for
smentlcdctl (see :doc:`../protocol/usb-lcd`).

Allocation and compression failures are fatal.

Encoding and Packing
====================

packet_encode() reserves PACKET_SIZE_MAX bytes per frame so the buffer fits
every frame in the worst case. Encoded packets are written back-to-back with no
padding between them.

Each frame is compressed with raw DEFLATE at CONFIG_PKT_COMPRESS_LEVEL using
fixed Huffman coding (see patch/use_fixed_huffman). Compressed payloads are
capped at PACKET_PAYLOAD_SIZE_MAX bytes.

Each payload is preceded by a header of PACKET_HEADER_SIZE bytes.
packet_encode() sets the LCD update mode to full replacement.

packet_encode_partial() reserves PACKET_SIZE_MAX bytes per packet up to
CONFIG_PKT_PARTIAL_MAX. It tries a full-replacement packet first. If that
doesn't fit, it splits the frame into pixel-aligned slices, emitting the first
as full replacement and the remaining slices as partial updates.

Stream Traversal
================

Encoded packets have variable length and no offset table. Consumers step through
the stream by calling packet_size() on each header to locate the next packet.

API Reference
=============

.. kernel-doc:: /include/packet.h
