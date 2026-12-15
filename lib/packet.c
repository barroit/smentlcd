// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 *
 * Header Format
 * =============
 *
 * 0x00
 *	Update mode.
 *
 *	0x11
 *		Full replacement.
 *
 *	0x18
 *		Partial update. Zero pixels retain existing content; non-zero
 *		pixels overwrite it.
 *
 * 0x01
 *	Unknown; always 0x0f.
 *
 * 0x02..0x03
 *	Raw DEFLATE payload size in bytes (16-bit little-endian), excluding the
 *	512-byte header. Compressed with fixed Huffman coding.
 *
 * 0x0c..0x0f
 *	Unknown; observed values vary by update mode.
 *
 *	Full replacement
 *		0x00 0x3f 0x01 0xef
 *
 *	Partial update
 *		0x00 0x00 0x00 0x0f
 *
 * All other header bytes are 0x00.
 */

#include "packet.h"

#include <string.h>
#include <sys/mman.h>

#include "libdeflate.h"
#include "print.h"
#include "xalloc.h"

/*
 * Shorten these goddamn names.
 */
#define __compressor libdeflate_compressor
#define __alloc_comp libdeflate_alloc_compressor
#define __free_comp  libdeflate_free_compressor
#define __compress   libdeflate_deflate_compress

void packet_encode(struct packet *packet, const uint8_t *src, size_t size,
		   size_t count)
{
	size_t nalloc = PACKET_SIZE_MAX * count;
	uint8_t *__buf = xmmap(NULL, nalloc, PROT_READ | PROT_WRITE,
			       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	struct __compressor *comp = __alloc_comp(CONFIG_PKT_COMPRESS_LEVEL);

	uint8_t *buf;
	size_t idx;

	if (!comp)
		die("failed to initialize image compressor");

	for (idx = 0, buf = __buf; idx < count; idx++) {
		uint8_t *payload = &buf[PACKET_HEADER_SIZE];
		size_t len = __compress(comp, src, size, payload,
					PACKET_PAYLOAD_SIZE_MAX);

		if (!len)
			die("compressed frame %zu exceeds %" PRIuMAX
			    "-byte limit", idx + 1,
			    (uintmax_t)PACKET_PAYLOAD_SIZE_MAX);

		memset(buf, 0, PACKET_HEADER_SIZE);

		buf[0x00] = 0x11;
		buf[0x01] = 0x0f;
		buf[0x02] = len & 0xff;
		buf[0x03] = len >> 8;
		buf[0x0c] = 0x00;
		buf[0x0d] = 0x3f;
		buf[0x0e] = 0x01;
		buf[0x0f] = 0xef;

		buf += PACKET_HEADER_SIZE + len;
		src += size;
	}

	packet->buf = __buf;
	packet->len = buf - __buf;
	packet->nalloc = nalloc;

	__free_comp(comp);
}

void packet_free(struct packet *packet)
{
	munmap(packet->buf, packet->nalloc);
}
