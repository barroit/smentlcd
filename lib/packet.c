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

#include "compiler.h"
#include "libdeflate.h"
#include "print.h"
#include "xalloc.h"

/*
 * Shorten these goddamn names.
 */
#define deflate_comp       libdeflate_compressor
#define deflate_alloc_comp libdeflate_alloc_compressor
#define deflate_free_comp  libdeflate_free_compressor
#define deflate_compress   libdeflate_deflate_compress

static struct deflate_comp *alloc_comp(void)
{
	int level = CONFIG_PKT_COMPRESS_LEVEL;
	struct deflate_comp *comp = deflate_alloc_comp(level);

	if (!comp)
		die("failed to initialize image compressor");

	return comp;
}

static size_t encode_full(struct deflate_comp *comp, uint8_t *buf,
			  const uint8_t *src, size_t size)
{
	uint8_t *payload = &buf[PACKET_HEADER_SIZE];
	size_t len = deflate_compress(comp, src, size, payload,
				      PACKET_PAYLOAD_SIZE_MAX);

	if (!len)
		return 0;

	memset(buf, 0, PACKET_HEADER_SIZE);

	buf[0x00] = 0x11;
	buf[0x01] = 0x0f;
	buf[0x02] = len & 0xff;
	buf[0x03] = len >> 8;
	buf[0x0c] = 0x00;
	buf[0x0d] = 0x3f;
	buf[0x0e] = 0x01;
	buf[0x0f] = 0xef;

	return PACKET_HEADER_SIZE + len;
}

void packet_encode(struct packet *packet, const uint8_t *src, size_t size,
		   size_t count)
{
	struct deflate_comp *comp = alloc_comp();
	size_t nalloc = PACKET_SIZE_MAX * count;
	uint8_t *__buf = xmmap(NULL, nalloc, PROT_READ | PROT_WRITE,
			       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

	uint8_t *buf;
	size_t i;

	for (i = 0, buf = __buf; i < count; i++) {
		size_t len = encode_full(comp, buf, src, size);

		if (!len)
			die("compressed frame %zu exceeds %" PRIuMAX "-byte limit",
			    i + 1, (uintmax_t)PACKET_PAYLOAD_SIZE_MAX);

		buf += len;
		src += size;
	}

	packet->buf = __buf;
	packet->len = buf - __buf;
	packet->nalloc = nalloc;

	deflate_free_comp(comp);
}

void packet_encode_partial(struct packet *packet, const uint8_t *src_full,
			   size_t size, size_t align, size_t *__count)
{
	struct deflate_comp *comp = alloc_comp();
	size_t nalloc = PACKET_SIZE_MAX * CONFIG_PKT_PARTIAL_MAX;

	uint8_t *__buf = xmmap(NULL, nalloc, PROT_READ | PROT_WRITE,
			       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	uint8_t *buf;

	uint8_t *__src_partial;
	uint8_t *src_partial;

	size_t count;
	size_t span;
	size_t len;

	buf = __buf;
	len = encode_full(comp, buf, src_full, size);
	if (len) {
		buf += len;
		count = 1;
		goto out;
	}

	__src_partial = xmmap(NULL, size, PROT_READ | PROT_WRITE,
			      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	src_partial = __src_partial;

	span = size;
	memcpy(src_partial, src_full, size);

	while (!len) {
		span = cc_align_down(span / 2, align);
		memset(&src_partial[span], 0, size - span);
		len = encode_full(comp, buf, src_partial, size);
	}

	src_partial += span;
	src_full += span;

	buf += len;
	span = size - span;
	count = 1;

	while (src_partial < &__src_partial[size]) {
		uint8_t *payload = &buf[PACKET_HEADER_SIZE];

		if (count == CONFIG_PKT_PARTIAL_MAX)
			die("compressed frame exceeds %d partial update packets",
			    CONFIG_PKT_PARTIAL_MAX);

		memset(__src_partial, 0, size);
		memcpy(src_partial, src_full, span);

		len = deflate_compress(comp, __src_partial, size, payload,
				       PACKET_PAYLOAD_SIZE_MAX);
		if (!len) {
			span = cc_align_down(span / 2, align);
			continue;
		}

		memset(buf, 0, PACKET_HEADER_SIZE);

		buf[0x00] = 0x18;
		buf[0x01] = 0x0f;
		buf[0x02] = len & 0xff;
		buf[0x03] = len >> 8;
		buf[0x0c] = 0x00;
		buf[0x0d] = 0x00;
		buf[0x0e] = 0x00;
		buf[0x0f] = 0x0f;

		buf += PACKET_HEADER_SIZE + len;
		count++;

		src_partial += span;
		src_full += span;
		span = &__src_partial[size] - src_partial;
	}

	munmap(__src_partial, size);

out:
	packet->buf = __buf;
	packet->len = buf - __buf;
	packet->nalloc = nalloc;
	*__count = count;

	deflate_free_comp(comp);
}

void packet_free(struct packet *packet)
{
	munmap(packet->buf, packet->nalloc);
}
