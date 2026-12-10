/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

#define IMAGE_WIDTH  640
#define IMAGE_HEIGHT 150
#define IMAGE_PIXELS (IMAGE_WIDTH * IMAGE_HEIGHT)
#define IMAGE_SAMPLE_SIZE (IMAGE_PIXELS * 2)

enum image_type {
	IMAGE_UNKNOWN,
	IMAGE_PNG,
	IMAGE_JPEG,
	IMAGE_GIF,
};

struct image {
	enum image_type type;
	uint8_t *buf;

	size_t count;
	size_t *delays;
};

void image_load(struct image *image, const char *filename);

void image_free(struct image *image);

#endif /* IMAGE_H */
