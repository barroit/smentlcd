/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

/**
 * macro IMAGE_WIDTH - Required image width in pixels.
 */
#define IMAGE_WIDTH  640

/**
 * macro IMAGE_HEIGHT - Required image height in pixels.
 */
#define IMAGE_HEIGHT 150

/**
 * macro IMAGE_PIXELS - Pixel count per frame.
 */
#define IMAGE_PIXELS (IMAGE_WIDTH * IMAGE_HEIGHT)

/**
 * macro IMAGE_PIXEL_SIZE - Byte size of one BGR565 pixel.
 */
#define IMAGE_PIXEL_SIZE 2

/**
 * macro IMAGE_SAMPLE_SIZE - Byte size of one BGR565 frame.
 */
#define IMAGE_SAMPLE_SIZE (IMAGE_PIXELS * IMAGE_PIXEL_SIZE)

/**
 * enum image_type - Supported input image formats.
 * @IMAGE_UNKNOWN: Infer format from the filename suffix.
 * @IMAGE_PNG: PNG image.
 * @IMAGE_JPEG: JPEG image.
 * @IMAGE_GIF: Animated or static GIF image.
 */
enum image_type {
	IMAGE_UNKNOWN,
	IMAGE_PNG,
	IMAGE_JPEG,
	IMAGE_GIF,
};

/**
 * struct image - Decoded BGR565 image frames.
 * @type: Input image format.
 * @buf: Contiguous BGR565 pixel data for all frames.
 * @count: Number of frames.
 * @delays: Per-frame display durations in milliseconds.
 */
struct image {
	enum image_type type;
	uint8_t *buf;

	size_t count;
	size_t *delays;
};

/**
 * image_load() - Load and convert an image file to BGR565 frames.
 * @image: Destination image structure with its type initialized.
 * @filename: Path to the image file.
 */
void image_load(struct image *image, const char *filename);

/**
 * image_free() - Release resources owned by a loaded image.
 * @image: Image initialized by image_load().
 */
void image_free(struct image *image);

#endif /* IMAGE_H */
