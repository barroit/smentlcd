/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef IPC_H
#define IPC_H

#define IPC_INTERFACE_NAME "sh.barroit." BUILD_REPO_NAME

struct dev_stat;

enum ipc_request_type {
	IPC_REQ_FRAME,
	IPC_REQ_STAT,
	__IPC_REQ_MAX,
};

enum ipc_response_type {
	IPC_RES_SUCCESS,
	IPC_RES_ERROR,
	IPC_RES_STAT,
};

struct ipc_request {
	enum ipc_request_type type;
	const char *method;
	union {
		int fd;
	};
};

struct ipc_response {
	enum ipc_response_type type;
	union {
		const char *error;
		struct dev_stat *st;
	};
};

void ipc_init_d(void);

void ipc_listen_d(void);

void ipc_init_c(void);

void ipc_push_req(enum ipc_request_type type, ...);

void ipc_send_all(void);

void ipc_wait_all(void);

#endif /* IPC_H */
