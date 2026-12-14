/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef IPC_H
#define IPC_H

/**
 * macro IPC_INTERFACE - Varlink interface name.
 */
#define IPC_INTERFACE "sh.barroit." BUILD_REPO_NAME

struct dev_stat;
struct playback_frames;

/**
 * enum ipc_request_type - IPC request types.
 * @IPC_REQ_PLAY: Load and start playback.
 * @IPC_REQ_PAUSE: Pause active playback.
 * @IPC_REQ_RESUME: Resume paused playback.
 * @IPC_REQ_RESTART: Restart loaded playback from the first frame.
 * @IPC_REQ_STAT: Query USB device status.
 * @IPC_REQ_RECOVER: Re-enable a disabled USB device.
 * @__IPC_REQ_MAX: Number of request types.
 */
enum ipc_request_type {
	IPC_REQ_PLAY,
	IPC_REQ_PAUSE,
	IPC_REQ_RESUME,
	IPC_REQ_RESTART,
	IPC_REQ_STAT,
	IPC_REQ_RECOVER,

	__IPC_REQ_MAX,
};

/**
 * enum ipc_response_type - IPC response types.
 * @IPC_RES_SUCCESS: Request completed without payload.
 * @IPC_RES_FAILURE: Request failed with a severity and message.
 * @IPC_RES_STAT: Request succeeded with device status.
 * @__IPC_RES_MAX: Number of response types.
 */
enum ipc_response_type {
	IPC_RES_SUCCESS,
	IPC_RES_FAILURE,
	IPC_RES_STAT,

	__IPC_RES_MAX,
};

/**
 * enum ipc_failure_type - IPC failure severity levels.
 * @IPC_FAIL_WARN: Harmless or redundant state mismatch.
 * @IPC_FAIL_ERROR: Operation can't be performed in the current runtime state.
 * @IPC_FAIL_FATAL: Protocol or request error.
 */
enum ipc_failure_type {
	IPC_FAIL_WARN,
	IPC_FAIL_ERROR,
	IPC_FAIL_FATAL,
};

/**
 * struct ipc_request - IPC request payload.
 * @type: Request type.
 * @frames: Encoded frames for %IPC_REQ_PLAY.
 */
struct ipc_request {
	enum ipc_request_type type;
	union {
		const struct playback_frames *frames;
	};
};

/**
 * struct ipc_response - IPC response payload.
 * @type: Response type.
 * @failure: Failure details for %IPC_RES_FAILURE.
 * @failure.type: Failure severity.
 * @failure.mesg: Diagnostic message.
 * @st: Pre-allocated device status buffer for %IPC_RES_STAT.
 */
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

/**
 * ipc_listen() - Start the daemon Varlink server.
 * @handler: Request callback invoked for each incoming call.
 *
 * Must be called after event_init().
 */
void ipc_listen(void (*handler)(const struct ipc_request *req,
				struct ipc_response *res));

/**
 * ipc_connect() - Connect to the daemon Varlink socket.
 */
void ipc_connect(void);

/**
 * ipc_call() - Send a synchronous IPC request to the daemon.
 * @req: Request to send.
 * @cb: Optional callback invoked with the reply on success, or %NULL.
 *
 * Reply payloads passed to @cb are valid only until @cb returns. Terminates
 * the process on failure.
 */
void ipc_call(const struct ipc_request *req,
	      void (*cb)(const struct ipc_response *res));

#endif /* IPC_H */
