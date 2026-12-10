// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "ipc.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <systemd/sd-path.h>
#include <systemd/sd-varlink.h>

#include "device.h"
#include "log.h"
#include "playback.h"
#include "rio.h"
#include "xalloc.h"
#include "xsystemd.h"

#define INIT_STAT_VAR(name, flags) {		\
	#name,					\
	SD_JSON_VARIANT_STRING,			\
	sd_json_dispatch_const_string,		\
	offsetof(struct dev_stat, name),	\
	flags,					\
}

struct ipc_ctx {
	struct sd_varlink *varlink;
};

static struct ipc_ctx ctx;

static const char *methods[__IPC_REQ_MAX] = {
	[IPC_REQ_PLAY] = IPC_INTERFACE ".Play",
	[IPC_REQ_STAT] = IPC_INTERFACE ".Stat",
};

static const struct sd_json_dispatch_field stat_var_table[] = {
	INIT_STAT_VAR(vendor_id, SD_JSON_MANDATORY),
	INIT_STAT_VAR(manufacturer, SD_JSON_NULLABLE),

	INIT_STAT_VAR(product_id, SD_JSON_MANDATORY),
	INIT_STAT_VAR(product, SD_JSON_NULLABLE),

	INIT_STAT_VAR(device_version, SD_JSON_MANDATORY),
	INIT_STAT_VAR(serial_number, SD_JSON_NULLABLE),
	INIT_STAT_VAR(usb_version, SD_JSON_MANDATORY),

	INIT_STAT_VAR(bus_number, SD_JSON_MANDATORY),
	INIT_STAT_VAR(port_path, SD_JSON_MANDATORY),

	INIT_STAT_VAR(device_address, SD_JSON_MANDATORY),
	INIT_STAT_VAR(device_speed, SD_JSON_NULLABLE),

	{},
};

void ipc_connect(void)
{
	int ret;
	char *socket;

	ret = sd_path_lookup(SD_PATH_USER_RUNTIME, "smentlcd.sock", &socket);
	if (ret < 0)
		die_errno2(-ret, "failed to resolve IPC socket path");

	ret = sd_varlink_connect_address(&ctx.varlink, socket);
	if (ret < 0)
		die_errno2(-ret, "can't connect to daemon via socket %s",
			   socket);

	ret = sd_varlink_set_allow_fd_passing_output(ctx.varlink, 1);
	if (ret < 0)
		die_errno2(-ret,
			   "can't enable outgoing file descriptor passing");

	ret = sd_varlink_set_relative_timeout(ctx.varlink,
					      CONFIG_IPC_REQ_TIMEOUT);
	if (ret < 0)
		die_errno2(-ret, "can't set IPC request timeout");

	free(socket);
}

static void push_frames(const struct playback_frames *frames)
{
	int ret;
	int fd;
	void *buf;

	fd = memfd_create("smentlcd_frames", MFD_CLOEXEC);
	if (fd == -1)
		die_errno("can't create memfd");

	ret = rftruncate(fd, frames->len);
	if (ret != 0)
		die_errno("can't set memfd size");

	buf = xmmap(NULL, frames->len, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
		    0);
	memcpy(buf, frames->buf, frames->len);
	munmap(buf, frames->len);

	ret = sd_varlink_push_fd(ctx.varlink, fd);
	if (ret < 0)
		die_errno2(-ret, "can't send file descriptor for %s",
			   methods[IPC_REQ_PLAY]);
}

static struct sd_json_variant *build_play_params(
	const struct playback_frames *frames)
{
	struct sd_json_variant *params = NULL;
	struct sd_json_variant **items;
	struct sd_json_variant *delays;
	size_t idx;

	items = xmalloc(sizeof(*items) * frames->count);
	for (idx = 0; idx < frames->count; idx++)
		xjson_alloc_u64(&items[idx], frames->delays[idx]);
	xjson_alloc_arr(&delays, items, frames->count);

	xjson_set_u64(&params, "len", frames->len);
	xjson_set_u64(&params, "count", frames->count);
	xjson_set_var(&params, "delays", delays);

	sd_json_variant_unref_many(items, frames->count);
	sd_json_variant_unref(delays);
	return params;
}

static void parse_error(struct ipc_response *res, struct sd_json_variant *reply,
			const char *failed)
{
	struct sd_json_variant *var;
	const char *mesg = failed;

	/*
	 * - Daemon error: reply is {"error": "device unavailable"}, so var
	 *   gives us the message.
	 * - Varlink error: reply can be NULL (no "parameters" field) or
	 *   non-NULL without an "error" key (e.g. {} or {"parameter": ...}).
	 */
	var = sd_json_variant_by_key(reply, "error");
	if (var)
		mesg = sd_json_variant_string(var);

	res->type = IPC_RES_ERROR;
	res->error = mesg;
}

static void parse_stat(struct ipc_response *res, struct dev_stat *st,
		       struct sd_json_variant *reply)
{
	int ret;

	ret = sd_json_dispatch(reply, stat_var_table, 0, st);
	if (ret < 0)
		die_errno2(-ret, "can't parse %s reply", methods[IPC_REQ_STAT]);

	res->type = IPC_RES_STAT;
	res->st = st;
}

void ipc_call(const struct ipc_request *req,
	      void (*cb)(const struct ipc_response *res))
{
	int ret;
	struct sd_json_variant *params = NULL;
	struct sd_json_variant *reply;
	const char *failed;

	struct dev_stat st = { 0 };
	struct ipc_response res = { 0 };

	switch (req->type) {
	case IPC_REQ_PLAY:
		push_frames(req->frames);
		params = build_play_params(req->frames);
	}

	ret = sd_varlink_call(ctx.varlink, methods[req->type], params, &reply,
			      &failed);
	if (ret < 0)
		die_errno2(-ret, "can't call method %s", methods[req->type]);

	sd_json_variant_unref(params);

	if (failed) {
		parse_error(&res, reply, failed);
	} else {
		switch (req->type) {
		case IPC_REQ_PLAY:
			res.type = IPC_RES_SUCCESS;
			break;
		case IPC_REQ_STAT:
			parse_stat(&res, &st, reply);
		}
	}

	cb(&res);
}
