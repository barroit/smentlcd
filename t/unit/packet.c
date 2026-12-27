// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "packet.h"

#include <stdlib.h>

#include "assert.h"
#include "image.h"
#include "libdeflate.h"
#include "test.h"

#define BUF_SIZE 512

TEST_DEFINE_POINT(packet_size)
{
	uint8_t header[PACKET_HEADER_SIZE] = { 0 };
	size_t len;

	tap->description = "packet_size reads the little-endian payload length";

	len = packet_size(header);
	ASSERT_EQ(len, PACKET_HEADER_SIZE);

	header[2] = 0x34;
	header[3] = 0x12;
	len = packet_size(header);
	ASSERT_EQ(len, PACKET_HEADER_SIZE + 0x1234);

	header[2] = 0xff;
	header[3] = 0xff;
	len = packet_size(header);
	ASSERT_EQ(len, PACKET_SIZE_MAX);
	return 0;
}

TEST_DEFINE_POINT(packet_encode_header)
{
	struct packet packet attr_cleanup(packet_free);
	uint8_t src[BUF_SIZE];
	uint8_t header[PACKET_HEADER_SIZE] = {
		[0x00] = 0x11,
		[0x01] = 0x0f,
		[0x0d] = 0x3f,
		[0x0e] = 0x01,
		[0x0f] = 0xef,
	};
	size_t idx;
	size_t len;

	tap->description = "packet_encode writes a full replacement header";

	for (idx = 0; idx < sizeof(src); idx++)
		src[idx] = idx;

	packet_encode(&packet, src, sizeof(src), 1);
	ASSERT_NOT_NULL(packet.buf);
	ASSERT_EQ(packet.nalloc, PACKET_SIZE_MAX);
	ASSERT_GT(packet.len, PACKET_HEADER_SIZE);
	ASSERT_LE(packet.len, packet.nalloc);

	len = packet.len - PACKET_HEADER_SIZE;
	ASSERT_GT(len, UINT8_MAX);
	header[2] = len & 0xff;
	header[3] = len >> 8;
	ASSERT_MEMEQ(packet.buf, header, sizeof(header));
	return 0;
}

static void free_dec(struct libdeflate_decompressor **dec)
{
	libdeflate_free_decompressor(*dec);
}

TEST_DEFINE_POINT(packet_encode_frames)
{
	struct packet packet attr_cleanup(packet_free);
	struct libdeflate_decompressor *dec attr_cleanup(free_dec) = NULL;
	const uint8_t src[2 * BUF_SIZE] = { [BUF_SIZE] = 0xff };
	uint8_t buf[BUF_SIZE];
	size_t idx;
	size_t offset = 0;

	tap->description = "packet_encode packs frames without padding";

	packet_encode(&packet, src, BUF_SIZE, 2);
	ASSERT_NOT_NULL(packet.buf);
	ASSERT_EQ(packet.nalloc, 2 * PACKET_SIZE_MAX);
	ASSERT_LE(packet.len, packet.nalloc);

	dec = libdeflate_alloc_decompressor();
	ASSERT_NOT_NULL(dec);

	for (idx = 0; idx < 2; idx++) {
		const uint8_t *payload;
		size_t len;
		size_t used;
		enum libdeflate_result ret;

		ASSERT_GT(packet.len - offset, PACKET_HEADER_SIZE);
		len = packet_size(&packet.buf[offset]) - PACKET_HEADER_SIZE;
		offset += PACKET_HEADER_SIZE;
		ASSERT_GT(len, 0);
		ASSERT_LE(len, packet.len - offset);

		payload = &packet.buf[offset];
		/* DEFLATE block type 01 uses fixed Huffman codes. */
		ASSERT_EQ((payload[0] >> 1) & 3, 1);
		ret = libdeflate_deflate_decompress_ex(dec, payload, len,
						      buf, sizeof(buf),
						      &used, NULL);
		ASSERT_EQ(ret, LIBDEFLATE_SUCCESS);
		ASSERT_EQ(used, len);
		ASSERT_MEMEQ(buf, &src[idx * BUF_SIZE], sizeof(buf));
		offset += len;
	}

	ASSERT_EQ(offset, packet.len);
	return 0;
}

TEST_DEFINE_POINT(packet_encode_partial_full)
{
	struct packet full attr_cleanup(packet_free);
	struct packet packet attr_cleanup(packet_free);
	const uint8_t src[BUF_SIZE] = { [BUF_SIZE - 1] = 0xff };
	size_t count = 0;

	tap->description = "packet_encode_partial uses one packet when possible";

	packet_encode(&full, src, sizeof(src), 1);
	packet_encode_partial(&packet, src, sizeof(src), IMAGE_PIXEL_SIZE,
			      &count);
	ASSERT_NOT_NULL(packet.buf);
	ASSERT_EQ(count, 1);
	ASSERT_EQ(packet.len, full.len);
	ASSERT_MEMEQ(packet.buf, full.buf, full.len);
	return 0;
}

TEST_DEFINE_POINT(packet_encode_partial_split)
{
	tap->description = "packet_encode_partial splits an oversized frame";

	if (CONFIG_PKT_PARTIAL_MAX < 2) {
		tap->directive.type = TAP_SKIP;
		tap->directive.reason = "splitting requires two packets";
		return 0;
	}

	struct packet packet attr_cleanup(packet_free);
	struct libdeflate_decompressor *dec attr_cleanup(free_dec) = NULL;
	uint8_t src[IMAGE_SAMPLE_SIZE];
	uint16_t buf[IMAGE_PIXELS];
	uint16_t frame[IMAGE_PIXELS] = { 0 };
	uint8_t header[PACKET_HEADER_SIZE] = { [0x01] = 0x0f };
	unsigned int seed = 1;
	size_t size = sizeof(src);
	size_t count = 0;
	size_t offset = 0;
	size_t idx;

	/* Halve the noisy frame to fit a two-packet limit. */
	if (CONFIG_PKT_PARTIAL_MAX < 4)
		size /= 2;

	for (idx = 0; idx < size; idx++)
		src[idx] = rand_r(&seed);

	packet_encode_partial(&packet, src, size, IMAGE_PIXEL_SIZE, &count);
	ASSERT_NOT_NULL(packet.buf);
	ASSERT_GT(count, 1);
	ASSERT_LE(count, CONFIG_PKT_PARTIAL_MAX);
	ASSERT_EQ(packet.nalloc, CONFIG_PKT_PARTIAL_MAX * PACKET_SIZE_MAX);
	ASSERT_LE(packet.len, packet.nalloc);

	dec = libdeflate_alloc_decompressor();
	ASSERT_NOT_NULL(dec);

	for (idx = 0; idx < count; idx++) {
		const uint8_t *payload;
		size_t len;
		size_t used;
		size_t pixel;
		enum libdeflate_result ret;

		ASSERT_GT(packet.len - offset, PACKET_HEADER_SIZE);
		len = packet_size(&packet.buf[offset]) - PACKET_HEADER_SIZE;
		header[0x00] = idx ? 0x18 : 0x11;
		header[0x02] = len & 0xff;
		header[0x03] = len >> 8;
		header[0x0d] = idx ? 0x00 : 0x3f;
		header[0x0e] = idx ? 0x00 : 0x01;
		header[0x0f] = idx ? 0x0f : 0xef;
		ASSERT_MEMEQ(&packet.buf[offset], header, sizeof(header));
		offset += PACKET_HEADER_SIZE;
		ASSERT_GT(len, 0);
		ASSERT_LE(len, packet.len - offset);

		payload = &packet.buf[offset];
		ret = libdeflate_deflate_decompress_ex(dec, payload, len,
						      buf, size, &used, NULL);
		ASSERT_EQ(ret, LIBDEFLATE_SUCCESS);
		ASSERT_EQ(used, len);
		for (pixel = 0; pixel < size / sizeof(*buf); pixel++) {
			if (!buf[pixel])
				continue;
			ASSERT_EQ(frame[pixel], 0);
			frame[pixel] = buf[pixel];
		}
		offset += len;
	}

	ASSERT_EQ(offset, packet.len);
	ASSERT_MEMEQ(frame, src, size);
	return 0;
}
