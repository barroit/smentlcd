// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdio.h>
#include <stdlib.h>

#include "device.h"
#include "ipc.h"
#include "parse_argv.h"
#include "print.h"

static const char *usage[] = {
	"smentlcdctl stat",
	NULL,
};

const char *help_stat = "query device information";

static void ipc_cb(const struct ipc_response *res)
{
	const struct dev_stat *st = res->st;

	printf("Vendor ID: %s\n", st->vendor_id);
	if (st->manufacturer)
		printf("Manufacturer: %s\n", st->manufacturer);

	printf("Product ID: %s\n", st->product_id);
	if (st->product)
		printf("Product: %s\n", st->product);

	printf("Device Version: %s\n", st->device_version);
	if (st->serial_number)
		printf("Serial Number: %s\n", st->serial_number);
	printf("USB Version: %s\n", st->usb_version);

	printf("Bus Number: %s\n", st->bus_number);
	printf("Port Path: %s\n", st->port_path);

	printf("Device Address: %s\n", st->device_address);
	if (st->device_speed)
		printf("Device Speed: %s\n", st->device_speed);
}

int cmd_stat(int argc, const char **argv)
{
	struct pa_opt opts[] = {
		PA_OPT_END(),
	};

	struct ipc_request req = {
		.type = IPC_REQ_STAT,
	};

	argc = pa_parse_args(argc, argv, opts, usage, PA_NO_BARE);
	if (argc)
		die("unexpected argument '%s'", argv[0]);

	ipc_connect();
	ipc_call(&req, ipc_cb);

	exit(0);
}
