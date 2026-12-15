// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "ipc.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <systemd/sd-id128.h>
#include <systemd/sd-json.h>
#include <systemd/sd-varlink-idl.h>
#include <systemd/sd-varlink.h>
#include <unistd.h>

#include "device.h"
#include "event.h"
#include "playback.h"
#include "print.h"
#include "xalloc.h"
#include "xsystemd.h"

#define DEFINE_METHOD    static SD_VARLINK_DEFINE_METHOD
#define DEFINE_ERROR     static SD_VARLINK_DEFINE_ERROR
#define DEFINE_INTERFACE static SD_VARLINK_DEFINE_INTERFACE

#define DEFINE_FIELD  SD_VARLINK_DEFINE_FIELD
#define DEFINE_INPUT  SD_VARLINK_DEFINE_INPUT
#define DEFINE_OUTPUT SD_VARLINK_DEFINE_OUTPUT

#define INIT_PLAY_VAR(name, type, dispatch) {		\
	#name,						\
	type,						\
	dispatch,					\
	offsetof(struct __playback_frames, name),	\
	SD_JSON_MANDATORY,				\
}

#define DECLARE_METHOD(name)						\
static int method_ ## name(struct sd_varlink *link,			\
			   struct sd_json_variant *parameters,		\
			   enum sd_varlink_method_flags_t flags,	\
			   void *userdata)

DECLARE_METHOD(play);
DECLARE_METHOD(pause);
DECLARE_METHOD(resume);
DECLARE_METHOD(restart);
DECLARE_METHOD(stat);
DECLARE_METHOD(recover);

struct __playback_frames {
	uint64_t len;
	uint64_t count;
	struct sd_json_variant *delays;
};

struct ipc_ctx {
	struct sd_varlink_server *server;

	void (*handler)(const struct ipc_request *req,
			struct ipc_response *res);
};

static struct ipc_ctx ctx;

struct method {
	const char *name;
	sd_varlink_method_t cb;
};

DEFINE_METHOD(Play,
	      DEFINE_INPUT(len, SD_VARLINK_INT, 0),
	      DEFINE_INPUT(count, SD_VARLINK_INT, 0),
	      DEFINE_INPUT(delays, SD_VARLINK_INT, SD_VARLINK_ARRAY));

DEFINE_METHOD(Pause);
DEFINE_METHOD(Resume);
DEFINE_METHOD(Restart);

DEFINE_METHOD(Stat,
	      DEFINE_OUTPUT(vendor_id, SD_VARLINK_STRING, 0),
	      DEFINE_OUTPUT(manufacturer, SD_VARLINK_STRING,
			    SD_VARLINK_NULLABLE),

	      DEFINE_OUTPUT(product_id, SD_VARLINK_STRING, 0),
	      DEFINE_OUTPUT(product, SD_VARLINK_STRING, SD_VARLINK_NULLABLE),

	      DEFINE_OUTPUT(device_version, SD_VARLINK_STRING, 0),
	      DEFINE_OUTPUT(serial_number, SD_VARLINK_STRING,
			    SD_VARLINK_NULLABLE),
	      DEFINE_OUTPUT(usb_version, SD_VARLINK_STRING, 0),

	      DEFINE_OUTPUT(bus_number, SD_VARLINK_STRING, 0),
	      DEFINE_OUTPUT(port_path, SD_VARLINK_STRING, 0),

	      DEFINE_OUTPUT(device_address, SD_VARLINK_STRING, 0),
	      DEFINE_OUTPUT(device_speed, SD_VARLINK_STRING,
			    SD_VARLINK_NULLABLE));

DEFINE_METHOD(Recover);

DEFINE_ERROR(Failure,
	     DEFINE_FIELD(type, SD_VARLINK_INT, 0),
	     DEFINE_FIELD(message, SD_VARLINK_STRING, 0));

DEFINE_INTERFACE(scheme, IPC_INTERFACE,
		 &vl_method_Play,
		 &vl_method_Pause,
		 &vl_method_Resume,
		 &vl_method_Restart,
		 &vl_method_Stat,
		 &vl_method_Recover,
		 &vl_error_Failure);

static struct method methods[] = {
	{ IPC_INTERFACE ".Play", method_play },
	{ IPC_INTERFACE ".Pause", method_pause },
	{ IPC_INTERFACE ".Resume", method_resume },
	{ IPC_INTERFACE ".Restart", method_restart },
	{ IPC_INTERFACE ".Stat", method_stat },
	{ IPC_INTERFACE ".Recover", method_recover },
	{},
};

static const struct sd_json_dispatch_field play_var_table[] = {
	INIT_PLAY_VAR(len, SD_JSON_VARIANT_UNSIGNED, sd_json_dispatch_uint64),
	INIT_PLAY_VAR(count, SD_JSON_VARIANT_UNSIGNED, sd_json_dispatch_uint64),
	INIT_PLAY_VAR(delays, SD_JSON_VARIANT_ARRAY,
		      sd_json_dispatch_variant_noref),
	{},
};

static int reply_failure(struct sd_varlink *link, enum ipc_failure_type type,
			 const char *msg)
{
	int ret;
	struct sd_json_variant *params = NULL;

	xsd_json_set_u64(&params, "type", type);
	xsd_json_set_str(&params, "message", msg);

	ret = sd_varlink_error(link, IPC_INTERFACE ".Failure", params);

	sd_json_variant_unref(params);
	return ret;
}

static int reply_stat(struct sd_varlink *link, const struct dev_stat *st)
{
	int ret;
	struct sd_json_variant *params = NULL;

	xsd_json_set_str(&params, "vendor_id", st->vendor_id);
	xsd_json_set_str(&params, "manufacturer", st->manufacturer);

	xsd_json_set_str(&params, "product_id", st->product_id);
	xsd_json_set_str(&params, "product", st->product);

	xsd_json_set_str(&params, "device_version", st->device_version);
	xsd_json_set_str(&params, "serial_number", st->serial_number);
	xsd_json_set_str(&params, "usb_version", st->usb_version);

	xsd_json_set_str(&params, "bus_number", st->bus_number);
	xsd_json_set_str(&params, "device_address", st->device_address);
	xsd_json_set_str(&params, "port_path", st->port_path);
	xsd_json_set_str(&params, "device_speed", st->device_speed);

	ret = sd_varlink_reply(link, params);

	sd_json_variant_unref(params);
	return ret;
}

static int reply(struct sd_varlink *link, const struct ipc_response *res)
{
	switch (res->type) {
	case IPC_RES_STAT:
		return reply_stat(link, res->st);
	case IPC_RES_FAILURE:
		return reply_failure(link, res->failure.type,
				     res->failure.msg);
	default:
		return sd_varlink_reply(link, NULL);
	}
}

static size_t *parse_delays(struct sd_json_variant *var, size_t count)
{
	size_t idx;
	size_t *delays;

	delays = xmalloc(sizeof(*delays) * count);
	for (idx = 0; idx < count; idx++) {
		struct sd_json_variant *item = sd_json_variant_by_index(var,
									idx);
		delays[idx] = sd_json_variant_unsigned(item);
	}

	return delays;
}

DECLARE_METHOD(play)
{
	int ret;
	const char *bad = NULL;
	int fd;
	uint8_t *buf;
	size_t *delays;

	struct __playback_frames __frames;
	struct playback_frames frames;

	struct ipc_request req = {
		.type = IPC_REQ_PLAY,
		.frames = &frames,
	};
	struct ipc_response res = { 0 };

	fd = sd_varlink_take_fd(link, 0);
	if (fd < 0) {
		pr_err("missing frames file descriptor for "
		       IPC_INTERFACE ".Play");
		goto err_param;
	}

	ret = sd_json_dispatch_full(parameters, play_var_table, NULL, 0,
				    &__frames, &bad);
	if (ret < 0) {
		if (bad)
			pr_err_errno2(-ret, "bad field '%s' in "
				      IPC_INTERFACE ".Play parameters", bad);
		else
			pr_err_errno2(-ret, "invalid parameters for "
				      IPC_INTERFACE ".Play");

		close(fd);
		goto err_param;
	}

	buf = xmmap(NULL, __frames.len, PROT_READ, MAP_PRIVATE, fd, 0);
	delays = parse_delays(__frames.delays, __frames.count);

	frames.buf = buf;
	frames.len = __frames.len;
	frames.count = __frames.count;
	frames.delays = delays;

	pr_debug("running");
	ctx.handler(&req, &res);

	close(fd);
	free(delays);
	munmap(buf, __frames.len);

	return reply(link, &res);

err_param:
	res.type = IPC_RES_FAILURE;
	res.failure.type = IPC_FAIL_FATAL;
	res.failure.msg = "invalid parameters, check journalctl for details";
	return reply(link, &res);
}

DECLARE_METHOD(pause)
{
	struct ipc_request req = {
		.type = IPC_REQ_PAUSE,
	};
	struct ipc_response res = { 0 };

	pr_debug("running");
	ctx.handler(&req, &res);

	return reply(link, &res);
}

DECLARE_METHOD(resume)
{
	struct ipc_request req = {
		.type = IPC_REQ_RESUME,
	};
	struct ipc_response res = { 0 };

	pr_debug("running");
	ctx.handler(&req, &res);

	return reply(link, &res);
}

DECLARE_METHOD(restart)
{
	struct ipc_request req = {
		.type = IPC_REQ_RESTART,
	};
	struct ipc_response res = { 0 };

	pr_debug("running");
	ctx.handler(&req, &res);

	return reply(link, &res);
}

DECLARE_METHOD(stat)
{
	struct dev_stat st;

	struct ipc_request req = {
		.type = IPC_REQ_STAT,
	};
	struct ipc_response res = {
		.st = &st,
	};

	pr_debug("running");
	ctx.handler(&req, &res);

	return reply(link, &res);
}

DECLARE_METHOD(recover)
{
	struct ipc_request req = {
		.type = IPC_REQ_RECOVER,
	};
	struct ipc_response res = { 0 };

	pr_debug("running");
	ctx.handler(&req, &res);

	return reply(link, &res);
}

static void require_systemd(void)
{
	int err;
	sd_id128_t id;
	char buf[SD_ID128_UUID_STRING_MAX];

	err = sd_id128_get_invocation(&id);
	if (err == -ENXIO)
		die("must be started via systemd(1)");
	else if (err < 0)
		die_errno2(-err, "failed to get invocation ID");

	sd_id128_to_uuid_string(id, buf);
	pr_debug("invocation ID %s", buf);
}

void ipc_listen(void (*handler)(const struct ipc_request *req,
				struct ipc_response *res))
{
	int ret;
	struct method *method;

	require_systemd();

	xsd_vl_server_alloc(&ctx.server,
			    SD_VARLINK_SERVER_ALLOW_FD_PASSING_INPUT);

	xsd_vl_server_add_iface(ctx.server, &vl_interface_scheme);

	ctx.handler = handler;
	for (method = methods; method->name; method++) 
		xsd_vl_server_bind_method(ctx.server, method->name, method->cb);

	xsd_vl_server_attach_event(ctx.server, __event_loop, 0);

	ret = xsd_vl_server_listen_auto(ctx.server);
	if (ret == 0)
		die("no socket provided (must be started via systemd)");
}
