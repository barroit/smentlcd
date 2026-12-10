/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef PACKET_H
#define PACKET_H

#include <stddef.h>
#include <stdint.h>

#define PACKET_HEADER_SIZE      512
#define PACKET_PAYLOAD_SIZE_MAX UINT16_MAX
#define PACKET_SIZE_MAX (PACKET_HEADER_SIZE + PACKET_PAYLOAD_SIZE_MAX)

struct packet {
	uint8_t *buf;
	size_t len;
	size_t nalloc;
};

void packet_encode(struct packet *packet, const uint8_t *src, size_t size,
		   size_t count);

void packet_free(struct packet *packet);

static inline size_t packet_size(const uint8_t *buf)
{
	return PACKET_HEADER_SIZE + (buf[0x002] | ((size_t)buf[0x003] << 8));
}

#endif /* PACKET_H */
