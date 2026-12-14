// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "image.h"

#include <ctype.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "calc.h"
#include "cpp.h"
#include "print.h"
#include "stb_image.h"
#include "strutil.h"
#include "xalloc.h"

static enum image_type match_image_type(const char *suffix)
{
	unsigned int idx_suffix;
	const char *suffixes[] = {
		"png",
		"jpeg",
		"jpg",
		"gif",
	};
	enum image_type types[] = {
		IMAGE_PNG,
		IMAGE_JPEG,
		IMAGE_JPEG,
		IMAGE_GIF,
	};

	for (idx_suffix = 0; idx_suffix < sizeof_array(suffixes);
	     idx_suffix++) {
		unsigned int idx_char;
		size_t len;

		len = strlen(suffixes[idx_suffix]);
		for (idx_char = 0; idx_char < len; idx_char++) {
			char c = tolower(suffix[idx_char]);

			if (c != suffixes[idx_suffix][idx_char])
				goto next;
		}

		if (!suffix[idx_char])
			return types[idx_suffix];
next:;
	}

	return IMAGE_UNKNOWN;
}

static enum image_type parse_image_type(const char *filename)
{
	const char *suffix;

	suffix = str_seek_suffix(filename, '.');
	if (suffix) {
		enum image_type type;

		type = match_image_type(suffix);
		if (type != IMAGE_UNKNOWN)
			return type;
	}

	die("can't recognize format of %s", filename);
}

static void to_bgr565(struct image *image)
{
	size_t idx;
	size_t pixels = IMAGE_PIXELS * image->count;
	uint8_t *src = image->buf;
	uint8_t *dst = image->buf;

	for (idx = 0; idx < pixels; idx++) {
		uint8_t r = src[0];
		uint8_t g = src[1];
		uint8_t b = src[2];
		uint16_t pixel;

		pixel = ((uint16_t)(b & 0xf8) << 8) |
			((uint16_t)(g & 0xfc) << 3) |
			((uint16_t)(r) >> 3);

		dst[0] = pixel & 0xff;
		dst[1] = pixel >> 8;

		src += 3;
		dst += 2;
	}
}

static int load_sample(struct image *image, const void *src, size_t size)
{
	int width;
	int height;
	int __channels;

	static size_t delays[] = {
		39393939,
	};

	image->buf = stbi_load_from_memory(src, size, &width, &height,
					   &__channels, STBI_rgb);
	if (!image->buf)
		return -1;
	if (width != IMAGE_WIDTH || height != IMAGE_HEIGHT)
		return -2;

	image->count = 1;
	image->delays = delays;

	to_bgr565(image);
	return 0;
}

static int load_samples(struct image *image, const void *src, size_t size)
{
	int width;
	int height;
	int count;
	int __channels;

	int *delays;
	int idx;

	image->buf = stbi_load_gif_from_memory(src, size, &delays, &width,
					       &height, &count, &__channels,
					       STBI_rgb);
	if (!image->buf)
		return -1;
	if (width != IMAGE_WIDTH || height != IMAGE_HEIGHT)
		return -2;

	image->count = count;
	image->delays = xmalloc(sizeof(*image->delays) * count);

	for (idx = 0; idx < count; idx++)
		image->delays[idx] = delays[idx];

	to_bgr565(image);
	stbi_image_free(delays);
	return 0;
}

void image_load(struct image *image, const char *filename)
{
	int err;
	int fd;
	struct stat st;
	void *buf;

	if (image->type == IMAGE_UNKNOWN)
		image->type = parse_image_type(filename);

	fd = open(filename, O_RDONLY);
	if (fd == -1)
		die_errno("can't open %s", filename);

	err = fstat(fd, &st);
	if (err)
		die_errno("can't read info for %s", filename);

	if (S_ISDIR(st.st_mode))
		die("%s is a directory, not an image file", filename);

	if (!S_ISREG(st.st_mode))
		die("%s is not a valid image file", filename);

	if (!st.st_size)
		die("%s is empty", filename);

	if (st.st_size > maxof(int))
		die("%s is too large (max %" PRIuMAX " MiB)", filename,
		    (maxof(int) + 1) >> 20);

	buf = xmmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);

	switch (image->type) {
	case IMAGE_PNG:
	case IMAGE_JPEG:
		err = load_sample(image, buf, st.st_size);
		break;
	case IMAGE_GIF:
		err = load_samples(image, buf, st.st_size);
	}

	switch (err) {
	case -1:
		die_stbi("can't load %s", filename);
	case -2:
		die("%s must be " STRINGIFY(IMAGE_WIDTH) "x"
		    STRINGIFY(IMAGE_HEIGHT) " pixels", filename);
	}

	close(fd);
	munmap(buf, st.st_size);
}

void image_free(struct image *image)
{
	stbi_image_free(image->buf);

	if (image->type == IMAGE_GIF)
		free(image->delays);
}
