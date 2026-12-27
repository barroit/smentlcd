/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef PACKET_H
#define PACKET_H

#include <stddef.h>
#include <stdint.h>

/**
 * macro PACKET_HEADER_SIZE - Packet header size in bytes.
 */
#define PACKET_HEADER_SIZE 512

/**
 * macro PACKET_PAYLOAD_SIZE_MAX - Maximum compressed payload size in bytes.
 */
#define PACKET_PAYLOAD_SIZE_MAX UINT16_MAX

/**
 * macro PACKET_SIZE_MAX - Maximum total size of a single packet in bytes.
 */
#define PACKET_SIZE_MAX (PACKET_HEADER_SIZE + PACKET_PAYLOAD_SIZE_MAX)

/**
 * struct packet - Buffer of encoded LCD packets.
 * @buf: Start of the encoded packet stream.
 * @len: Encoded stream length in bytes.
 * @nalloc: Reserved buffer size in bytes.
 */
struct packet {
	uint8_t *buf;
	size_t len;
	size_t nalloc;
};

/**
 * packet_encode() - Encode frames into a packed stream of LCD packets.
 * @packet: Destination packet buffer.
 * @src: Contiguous input frame buffer.
 * @size: Byte size of a single input frame.
 * @count: Number of input frames.
 */
void packet_encode(struct packet *packet, const uint8_t *src, size_t size,
		   size_t count);

/**
 * packet_encode_partial() - Encode a frame into a packed stream of LCD packets.
 * @packet: Destination packet buffer.
 * @src: Input frame buffer.
 * @size: Byte size of the input frame.
 * @align: Power-of-two byte alignment for partial packet split boundaries.
 * @count: Output number of encoded packets.
 *
 * Uses partial update packets when the frame doesn't fit in a single packet.
 */
void packet_encode_partial(struct packet *packet, const uint8_t *src,
			   size_t size, size_t align, size_t *count);

/**
 * packet_free() - Release a packet buffer.
 * @packet: Packet buffer initialized by packet_encode().
 */
void packet_free(struct packet *packet);

/**
 * packet_size() - Read the total size of an encoded packet.
 * @buf: Pointer to the start of a packet header.
 *
 * Return: Header size plus the encoded payload length in bytes.
 */
static inline size_t packet_size(const uint8_t *buf)
{
	return PACKET_HEADER_SIZE + (buf[0x002] | ((size_t)buf[0x003] << 8));
}

#endif /* PACKET_H */
