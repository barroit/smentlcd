// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "ipc.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <systemd/sd-json.h>
#include <systemd/sd-path.h>
#include <systemd/sd-varlink.h>

#include "device.h"
#include "playback.h"
#include "print.h"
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
	[IPC_REQ_PAUSE] = IPC_INTERFACE ".Pause",
	[IPC_REQ_RESUME] = IPC_INTERFACE ".Resume",
	[IPC_REQ_RESTART] = IPC_INTERFACE ".Restart",
	[IPC_REQ_STAT] = IPC_INTERFACE ".Stat",
	[IPC_REQ_RECOVER] = IPC_INTERFACE ".Recover",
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
	int err;
	char *__name;
	const char *name;

	xsd_path_lookup(SD_PATH_USER_RUNTIME, "smentlcd.sock", &__name);

	name = __name;
	err = sd_varlink_connect_address(&ctx.varlink, name);
	if (err < 0)
		die_errno2(-err, "failed to connect to daemon");

	xsd_vl_allow_fd_out(ctx.varlink, 1);

	xsd_vl_set_timeout(ctx.varlink, CONFIG_IPC_REQ_TIMEOUT);

	free(__name);
}

static void push_frames(const struct playback_frames *frames)
{
	int err;
	int fd;
	void *buf;

	fd = memfd_create("smentlcd_frames", MFD_CLOEXEC);
	if (fd == -1)
		die_errno("failed to allocate frame buffer");

	err = rftruncate(fd, frames->len);
	if (err != 0)
		die_errno("failed to resize frame buffer");

	buf = xmmap(NULL, frames->len, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
		    0);
	memcpy(buf, frames->buf, frames->len);
	munmap(buf, frames->len);

	xsd_vl_push_fd(ctx.varlink, fd);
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
		xsd_json_alloc_u64(&items[idx], frames->delays[idx]);
	xsd_json_alloc_arr(&delays, items, frames->count);

	xsd_json_set_u64(&params, "len", frames->len);
	xsd_json_set_u64(&params, "count", frames->count);
	xsd_json_set_var(&params, "delays", delays);

	sd_json_variant_unref_many(items, frames->count);
	sd_json_variant_unref(delays);
	return params;
}

static void exit_failure(struct sd_json_variant *reply, const char *err_id)
{
	if (!strcmp(err_id, IPC_INTERFACE ".Failure")) {
		struct sd_json_variant *type_var;
		struct sd_json_variant *msg_var;
		uint64_t type;
		const char *msg;

		type_var = sd_json_variant_by_key(reply, "type");
		type = sd_json_variant_unsigned(type_var);

		msg_var = sd_json_variant_by_key(reply, "message");
		msg = sd_json_variant_string(msg_var);

		switch (type) {
		case IPC_FAIL_WARN:
			pr_warn("%s", msg);
			exit(EXIT_SUCCESS);
		case IPC_FAIL_ERROR:
			pr_err("%s", msg);
			exit(EXIT_FAILURE);
		case IPC_FAIL_FATAL:
			die("%s", msg);
		}
	} else {
		int err = sd_varlink_error_to_errno(err_id, reply);

		die_errno2(-err, "daemon request failed");
	}
}

static void parse_stat(struct sd_json_variant *reply, struct ipc_response *res,
		       struct dev_stat *st)
{
	xsd_json_dispatch(reply, stat_var_table, 0, st);

	res->type = IPC_RES_STAT;
	res->st = st;
}

void ipc_call(const struct ipc_request *req,
	      void (*cb)(const struct ipc_response *res))
{
	int err;
	struct sd_json_variant *params = NULL;
	struct sd_json_variant *reply;
	const char *err_id;

	struct dev_stat st = { 0 };
	struct ipc_response res = { 0 };

	switch (req->type) {
	case IPC_REQ_PLAY:
		push_frames(req->frames);
		params = build_play_params(req->frames);
	}

	err = sd_varlink_call(ctx.varlink, methods[req->type], params, &reply,
			      &err_id);
	if (err < 0)
		die_errno2(-err, "daemon request failed");
	sd_json_variant_unref(params);

	if (err_id)
		exit_failure(reply, err_id);

	switch (req->type) {
	case IPC_REQ_PLAY:
	case IPC_REQ_PAUSE:
	case IPC_REQ_RESUME:
	case IPC_REQ_RESTART:
	case IPC_REQ_RECOVER:
		res.type = IPC_RES_SUCCESS;
		break;
	case IPC_REQ_STAT:
		parse_stat(reply, &res, &st);
	}

	if (cb)
		cb(&res);
}
