// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "ipc.h"

#include <stdarg.h>
#include <stdlib.h>
#include <systemd/sd-path.h>
#include <systemd/sd-varlink.h>
#include <time.h>

#include "device.h"
#include "log.h"
#include "list.h"
#include "size.h"
#include "xalloc.h"

#define __stat_field(name, flags) {		\
	#name,					\
	SD_JSON_VARIANT_STRING,			\
	sd_json_dispatch_const_string,		\
	offsetof(struct dev_stat, name),	\
	flags,					\
}

struct ipc_task {
	struct ipc_request req;
	struct list_head list;

	unsigned int idx;
	struct timespec sent;
};

struct ipc_ctx {
	char *socket;
	sd_varlink *link;

	struct list_head task_queue;
};

static struct ipc_ctx ctx;

static const char *method_table[__IPC_REQ_MAX] = {
	[IPC_REQ_FRAME] = IPC_INTERFACE_NAME ".Frame",
	[IPC_REQ_STAT]  = IPC_INTERFACE_NAME ".Stat",
};

static const sd_json_dispatch_field stat_field_table[] = {
	__stat_field(vendor_id, SD_JSON_MANDATORY),
	__stat_field(manufacturer, SD_JSON_NULLABLE),

	__stat_field(product_id, SD_JSON_MANDATORY),
	__stat_field(product, SD_JSON_NULLABLE),

	__stat_field(device_version, SD_JSON_MANDATORY),
	__stat_field(serial_number, SD_JSON_NULLABLE),
	__stat_field(usb_version, SD_JSON_MANDATORY),

	__stat_field(bus_number, SD_JSON_MANDATORY),
	__stat_field(port_path, SD_JSON_MANDATORY),

	__stat_field(device_address, SD_JSON_MANDATORY),
	__stat_field(device_speed, SD_JSON_NULLABLE),

	{},
};

static void recv_stat_reply(struct ipc_task *task, sd_json_variant *reply)
{
	int err;
	struct dev_stat st = { 0 };

	err = sd_json_dispatch(reply, stat_field_table, 0, &st);
	if (err < 0)
		die_errno2(-err, "can't parse %s reply",
			   method_table[task->req.type]);

	printf("Vendor ID: %s\n", st.vendor_id);
	if (st.manufacturer)
		printf("Manufacturer: %s\n", st.manufacturer);

	printf("Product ID: %s\n", st.product_id);
	if (st.product)
		printf("Product: %s\n", st.product);

	printf("Device Version: %s\n", st.device_version);
	if (st.serial_number)
		printf("Serial Number: %s\n", st.serial_number);
	printf("USB Version: %s\n", st.usb_version);

	printf("Bus Number: %s\n", st.bus_number);
	printf("Port Path: %s\n", st.port_path);

	printf("Device Address: %s\n", st.device_address);
	if (st.device_speed)
		printf("Device Speed: %s\n", st.device_speed);
}

static int recv_reply(sd_varlink *link, sd_json_variant *reply,
		      const char *failed, sd_varlink_reply_flags_t flags,
		      void *userdata)
{
	struct ipc_task *task;

	task = list_first_entry(&ctx.task_queue, struct ipc_task, list);

	if (failed) {
		sd_json_variant *obj = sd_json_variant_by_key(reply, "error");
		const char *mesg = sd_json_variant_string(obj);

		__log_die(mesg,
			  "%s failed at runtime [%u:%" PRIu64 ".%" PRIu64 "]",
			  method_table[task->req.type], task->idx,
			  (uint64_t)task->sent.tv_sec,
			  (uint64_t)task->sent.tv_nsec / 1000);
	}

	switch (task->req.type) {
	case IPC_REQ_STAT:
		recv_stat_reply(task, reply);
	}

	list_del(&task->list);
	free(task);

	return 0;
}

void ipc_init_c(void)
{
	int err;

	err = sd_path_lookup(SD_PATH_USER_RUNTIME, CONFIG_IPC_SOCKET_NAME,
			     &ctx.socket);
	if (err < 0)
		die_errno2(-err, "failed to resolve IPC socket path");

	err = sd_varlink_connect_address(&ctx.link, ctx.socket);
	if (err < 0)
		die_errno2(-err, "can't connect to daemon via socket %s",
			   ctx.socket);

	err = sd_varlink_set_allow_fd_passing_output(ctx.link, 1);
	if (err < 0)
		die_errno2(-err,
			   "can't enable outgoing file descriptor passing");

	err = sd_varlink_bind_reply(ctx.link, recv_reply);
	if (err < 0)
		die_errno2(-err, "can't bind varlink reply callback");

	list_head_init(&ctx.task_queue);
}

void ipc_push_req(enum ipc_request_type type, ...)
{
	struct ipc_task *task;
	static size_t cnt;
	va_list ap;

	task = xmalloc(sizeof(*task));
	task->req.type = type;
	task->idx = cnt;
	task->sent.tv_sec = 39;
	task->sent.tv_nsec = 39;

	va_start(ap, type);
	switch (type) {
	case IPC_REQ_FRAME:
		task->req.fd = va_arg(ap, int);
	}
	va_end(ap);

	list_add_tail(&task->list, &ctx.task_queue);
	cnt++;
}

static void send_frame_fd(struct ipc_task *task)
{
	int err;

	err = sd_varlink_push_fd(ctx.link, task->req.fd);
	if (err < 0)
		die_errno2(-err, "can't send file descriptor for %s",
			   method_table[task->req.type]);
}

void ipc_send_all(void)
{
	struct ipc_task *task;

	list_foreach_entry(task, &ctx.task_queue, list) {
		int err;
		const char *method = method_table[task->req.type];

		switch (task->req.type) {
		case IPC_REQ_FRAME:
			send_frame_fd(task);
		}

		err = sd_varlink_invoke(ctx.link, method, NULL);
		if (err < 0)
			die_errno2(-err, "can't call method %s", method);

		err = clock_gettime(CLOCK_REALTIME, &task->sent);
		if (err)
			warn("failed to record timestamp for task");
	}
}

void ipc_wait_all(void)
{
	while (!list_is_empty(&ctx.task_queue)) {
		int ret;

		ret = sd_varlink_process(ctx.link);
		if (ret < 0)
			die_errno2(-ret, "can't process varlink connection");

		if (ret > 0)
			continue;

		ret = sd_varlink_wait(ctx.link, CONFIG_IPC_REQ_TIMEOUT);
		if (ret < 0) {
			die_errno2(-ret, "can't wait for varlink connection");
		} else if (!ret) {
			struct ipc_task *task;

			task = list_first_entry(&ctx.task_queue,
						struct ipc_task, list);
			die("varlink request for %s timed out [%u:%" PRIu64 ".%" PRIu64 "]",
			    method_table[task->req.type], task->idx,
			    (uint64_t)task->sent.tv_sec,
			    (uint64_t)task->sent.tv_nsec / 1000);
		}
	}
}
