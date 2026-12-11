// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "image.h"
#include "ipc.h"
#include "log.h"
#include "packet.h"
#include "parse_argv.h"
#include "playback.h"

static const char *usage[] = {
	"smentlcdctl play [<options>] <filename>",
	NULL,
};

const char *help_play = "play the image";

static void ipc_cb(const struct ipc_response *res)
{
	if (res->type == IPC_RES_ERROR)
		die("%s", res->error);
}

int cmd_play(int argc, const char **argv)
{
	struct image image = {
		.type = IMAGE_UNKNOWN,
	};
	struct packet packet;
	struct playback_frames frames;

	struct pa_opt opts[] = {
		PA_OPT_CMDMODE("png", 0, &image.type, IMAGE_PNG,
			       "treat image as PNG"),
		PA_OPT_CMDMODE("jpeg", 0, &image.type, IMAGE_JPEG,
			       "treat image as JPEG"),
		PA_OPT_CMDMODE("gif", 0, &image.type, IMAGE_GIF,
			       "treat image as GIF"),
		PA_OPT_END(),
	};

	struct ipc_request req = {
		.type = IPC_REQ_PLAY,
		.frames = &frames,
	};

	argc = pa_parse_args(argc, argv, opts, usage, 0);
	if (argc != 1)
		die("single image filename expected");

	ipc_connect();

	image_load(&image, argv[0]);
	packet_encode(&packet, image.buf, IMAGE_SAMPLE_SIZE, image.count);

	frames.buf = packet.buf;
	frames.len = packet.len;
	frames.count = image.count;
	frames.delays = image.delays;

	ipc_call(&req, ipc_cb);

	exit(0);
}
