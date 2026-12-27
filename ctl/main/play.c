// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>
#include <string.h>

#include "cli.h"
#include "image.h"
#include "ipc.h"
#include "packet.h"
#include "playback.h"
#include "print.h"
#include "xalloc.h"

static const char *usage[] = {
	"smentlcdctl play [<options>] <filename>",
	NULL,
};

const char *help_play = "play the image";

int cmd_play(int argc, const char **argv)
{
	struct image image = {
		.type = IMAGE_UNKNOWN,
	};

	struct packet packet;
	struct playback_frames frames;
	size_t count;
	size_t *delays;

	struct cli_entry opts[] = {
		CLI_MODE("png", 0, "treat image as PNG",
			 &image.type, IMAGE_PNG),
		CLI_MODE("jpeg", 0, "treat image as JPEG",
			 &image.type, IMAGE_JPEG),
		CLI_MODE("gif", 0, "treat image as GIF",
			 &image.type, IMAGE_GIF),
		CLI_END(),
	};

	struct ipc_request req = {
		.type = IPC_REQ_PLAY,
		.frames = &frames,
	};

	argc = cli_parse(argc, argv, opts, usage, 0);
	if (argc == 0)
		die("missing image filename");
	else if (argc > 1)
		die("unexpected argument '%s'", argv[1]);

	ipc_connect();

	image_load(&image, argv[0]);
	count = image.count;
	delays = image.delays;

	if (image.type == IMAGE_PNG || image.type == IMAGE_JPEG) {
		packet_encode_partial(&packet, image.buf, IMAGE_SAMPLE_SIZE,
				      IMAGE_PIXEL_SIZE, &count);

		if (count != image.count) {
			size_t nalloc = count * sizeof(*delays);

			delays = xmalloc(nalloc);
			memset(delays, 0, nalloc);
			delays[count - 1] = *image.delays;
		}
	} else {
		packet_encode(&packet, image.buf, IMAGE_SAMPLE_SIZE,
			      image.count);
	}

	frames.buf = packet.buf;
	frames.len = packet.len;
	frames.count = count;
	frames.delays = delays;

	ipc_call(&req, NULL);

	exit(0);
}
