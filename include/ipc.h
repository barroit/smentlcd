/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef IPC_H
#define IPC_H

#define IPC_INTERFACE "sh.barroit." BUILD_REPO_NAME

struct dev_stat;
struct playback_frames;

enum ipc_request_type {
	IPC_REQ_PLAY,
	IPC_REQ_PAUSE,
	IPC_REQ_RESUME,
	IPC_REQ_RESTART,
	IPC_REQ_STAT,

	__IPC_REQ_MAX,
};

enum ipc_response_type {
	IPC_RES_SUCCESS,
	IPC_RES_FAILURE,
	IPC_RES_STAT,

	__IPC_RES_MAX,
};

enum ipc_failure_type {
	IPC_FAIL_WARN,
	IPC_FAIL_ERROR,
	IPC_FAIL_FATAL,
};

struct ipc_request {
	enum ipc_request_type type;
	union {
		const struct playback_frames *frames;
	};
};

struct ipc_response {
	enum ipc_response_type type;
	union {
		struct {
			enum ipc_failure_type type;
			const char *mesg;
		} failure;
		struct dev_stat *st;
	};
};

void ipc_listen(void (*handler)(const struct ipc_request *req,
				struct ipc_response *res));

void ipc_connect(void);

void ipc_call(const struct ipc_request *req,
	      void (*cb)(const struct ipc_response *res));

#endif /* IPC_H */
