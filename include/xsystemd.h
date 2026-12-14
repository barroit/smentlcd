/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef XSYSTEMD_H
#define XSYSTEMD_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

enum __xsd_symbol {
	__xsd_json_set_u64,
	__xsd_json_set_str,
	__xsd_json_set_var,
	__xsd_json_alloc_u64,
	__xsd_json_alloc_arr,
	__xsd_json_dispatch,

	__xsd_ev_default,
	__xsd_ev_loop,
	__xsd_ev_add_signal,
	__xsd_ev_add_defer,
	__xsd_ev_add_timer,
	__xsd_ev_add_io,
	__xsd_ev_src_set_enabled,
	__xsd_ev_src_get_time,
	__xsd_ev_src_set_time,

	__xsd_vl_server_alloc,
	__xsd_vl_server_add_iface,
	__xsd_vl_server_bind_method,
	__xsd_vl_server_attach_event,
	__xsd_vl_server_listen_auto,
	__xsd_vl_connect_addr,
	__xsd_vl_set_timeout,
	__xsd_vl_allow_fd_out,
	__xsd_vl_push_fd,
	__xsd_vl_call,

	__xsd_path_lookup,

	__XSD_SYMBOL_MAX,
};

/**
 * macro xsd_json_set_u64 - Wrap sd_json_variant_set_field_unsigned().
 * @v: Pointer to the target JSON variant.
 * @key: Field name.
 * @val: Unsigned integer value.
 */
#define xsd_json_set_u64(v, key, val) \
	__xsd(json_set_u64, v, key, (uint64_t)(val))

/**
 * macro xsd_json_set_str - Wrap sd_json_variant_set_field_string().
 * @v: Pointer to the target JSON variant.
 * @key: Field name.
 * @val: String value, or %NULL.
 */
#define xsd_json_set_str(v, key, val) __xsd(json_set_str, v, key, val)

/**
 * macro xsd_json_set_var - Wrap sd_json_variant_set_field().
 * @v: Pointer to the target JSON variant.
 * @key: Field name.
 * @val: Variant value.
 */
#define xsd_json_set_var(v, key, val) __xsd(json_set_var, v, key, val)

/**
 * macro xsd_json_alloc_u64 - Wrap sd_json_variant_new_unsigned().
 * @v: Pointer to receive the allocated variant.
 * @val: Unsigned integer value.
 */
#define xsd_json_alloc_u64(v, val) __xsd(json_alloc_u64, v, (uint64_t)(val))

/**
 * macro xsd_json_alloc_arr - Wrap sd_json_variant_new_array().
 * @v: Pointer to receive the allocated array variant.
 * @arr: Array of element variants.
 * @n: Number of elements in @arr.
 */
#define xsd_json_alloc_arr(v, arr, n) __xsd(json_alloc_arr, v, arr, (size_t)(n))

/**
 * macro xsd_json_dispatch - Wrap sd_json_dispatch().
 * @var: JSON object variant to unpack.
 * @table: Dispatch field table.
 * @flags: Dispatch flags.
 * @data: Destination structure pointer.
 */
#define xsd_json_dispatch(var, table, flags, data) \
	__xsd(json_dispatch, var, table, (int64_t)(flags), (void *)(data))

/**
 * macro xsd_ev_default - Wrap sd_event_default().
 * @ev: Pointer to receive the default event loop.
 */
#define xsd_ev_default(ev) __xsd(ev_default, ev)

/**
 * macro xsd_ev_loop - Wrap sd_event_loop().
 * @ev: Event loop to run.
 *
 * Return: Exit code returned by sd_event_loop().
 */
#define xsd_ev_loop(ev) __xsd(ev_loop, ev)

/**
 * macro xsd_ev_add_signal - Exit the event loop on receipt of a signal.
 * @ev: Event loop.
 * @sig: Blocked signal number.
 */
#define xsd_ev_add_signal(ev, sig) __xsd(ev_add_signal, ev, sig)

/**
 * macro xsd_ev_add_defer - Wrap sd_event_add_defer().
 * @ev: Event loop.
 * @src: Pointer to receive the event source.
 * @cb: Deferred event callback.
 * @data: User data passed to @cb.
 */
#define xsd_ev_add_defer(ev, src, cb, data) \
	__xsd(ev_add_defer, ev, src, cb, (void *)(data))

/**
 * macro xsd_ev_add_timer - Wrap sd_event_add_time_relative().
 * @ev: Event loop.
 * @src: Pointer to receive the event source.
 * @clk: Clock identifier.
 * @usec: Relative timeout in microseconds.
 * @slack: Timer accuracy in microseconds.
 * @cb: Timer callback.
 * @data: User data passed to @cb.
 */
#define xsd_ev_add_timer(ev, src, clk, usec, slack, cb, data) \
	__xsd(ev_add_timer, ev, src, (clockid_t)(clk), (uint64_t)(usec), \
	      (uint64_t)(slack), cb, (void *)(data))

/**
 * macro xsd_ev_add_io - Wrap sd_event_add_io().
 * @ev: Event loop.
 * @src: Pointer to receive the event source.
 * @fd: File descriptor to monitor.
 * @events: Epoll event mask.
 * @cb: I/O callback.
 * @data: User data passed to @cb.
 */
#define xsd_ev_add_io(ev, src, fd, events, cb, data) \
	__xsd(ev_add_io, ev, src, fd, (uint32_t)(events), cb, (void *)(data))

/**
 * macro xsd_ev_src_set_enabled - Wrap sd_event_source_set_enabled().
 * @src: Event source.
 * @mode: Enable mode (%SD_EVENT_OFF, %SD_EVENT_ON, or %SD_EVENT_ONESHOT).
 */
#define xsd_ev_src_set_enabled(src, mode) __xsd(ev_src_set_enabled, src, mode)

/**
 * macro xsd_ev_src_get_time - Wrap sd_event_source_get_time().
 * @src: Timer event source.
 * @usec: Pointer to receive the expiry timestamp in microseconds.
 */
#define xsd_ev_src_get_time(src, usec) __xsd(ev_src_get_time, src, usec)

/**
 * macro xsd_ev_src_set_time - Wrap sd_event_source_set_time().
 * @src: Timer event source.
 * @usec: Expiry timestamp in microseconds.
 */
#define xsd_ev_src_set_time(src, usec) \
	__xsd(ev_src_set_time, src, (uint64_t)(usec))

/**
 * macro xsd_vl_server_alloc - Wrap sd_varlink_server_new().
 * @server: Pointer to receive the allocated Varlink server.
 * @flags: Server flags.
 */
#define xsd_vl_server_alloc(server, flags) \
	__xsd(vl_server_alloc, server, (int64_t)(flags))

/**
 * macro xsd_vl_server_add_iface - Wrap sd_varlink_server_add_interface().
 * @server: Varlink server.
 * @iface: Varlink interface definition.
 */
#define xsd_vl_server_add_iface(server, iface) \
	__xsd(vl_server_add_iface, server, iface)

/**
 * macro xsd_vl_server_bind_method - Wrap sd_varlink_server_bind_method().
 * @srv: Varlink server.
 * @method: Fully qualified method name.
 * @cb: Method handler callback.
 */
#define xsd_vl_server_bind_method(srv, method, cb) \
	__xsd(vl_server_bind_method, srv, method, cb)

/**
 * macro xsd_vl_server_attach_event - Wrap sd_varlink_server_attach_event().
 * @srv: Varlink server.
 * @ev: Event loop.
 * @prio: Event source priority.
 */
#define xsd_vl_server_attach_event(srv, ev, prio) \
	__xsd(vl_server_attach_event, srv, ev, (int64_t)(prio))

/**
 * macro xsd_vl_server_listen_auto - Wrap sd_varlink_server_listen_auto().
 * @srv: Varlink server.
 *
 * Return: Number of inherited listening sockets acquired.
 */
#define xsd_vl_server_listen_auto(srv) __xsd(vl_server_listen_auto, srv)

/**
 * macro xsd_vl_connect_addr - Wrap sd_varlink_connect_address().
 * @vl: Pointer to receive the Varlink connection.
 * @addr: Socket address path.
 */
#define xsd_vl_connect_addr(vl, addr) __xsd(vl_connect_addr, vl, addr)

/**
 * macro xsd_vl_set_timeout - Wrap sd_varlink_set_relative_timeout().
 * @vl: Varlink connection.
 * @timeout: Relative timeout in microseconds.
 */
#define xsd_vl_set_timeout(vl, timeout) \
	__xsd(vl_set_timeout, vl, (uint64_t)(timeout))

/**
 * macro xsd_vl_allow_fd_out - Wrap sd_varlink_set_allow_fd_passing_output().
 * @vl: Varlink connection.
 * @enable: Nonzero to enable outgoing file descriptor passing.
 */
#define xsd_vl_allow_fd_out(vl, enable) __xsd(vl_allow_fd_out, vl, enable)

/**
 * macro xsd_vl_push_fd - Wrap sd_varlink_push_fd().
 * @vl: Varlink connection.
 * @fd: File descriptor to attach to the next call.
 */
#define xsd_vl_push_fd(vl, fd) __xsd(vl_push_fd, vl, fd)

/**
 * macro xsd_vl_call - Wrap sd_varlink_call().
 * @vl: Varlink connection.
 * @method: Fully qualified method name.
 * @params: Request parameters variant, or %NULL.
 * @reply: Pointer to receive the reply variant.
 * @err_id: Pointer to receive the error identifier, or %NULL on success.
 */
#define xsd_vl_call(vl, method, params, reply, err_id) \
	__xsd(vl_call, vl, method, params, reply, err_id)

/**
 * macro xsd_path_lookup - Wrap sd_path_lookup().
 * @type: Path type identifier.
 * @suffix: Optional relative suffix, or %NULL.
 * @path: Pointer to receive the allocated path string.
 */
#define xsd_path_lookup(type, suffix, path) \
	__xsd(path_lookup, (uint64_t)(type), suffix, path)

#define __xsd(name, ...) \
	__xsd_call(__FILE__, __LINE__, __func__, __xsd_ ## name, "sd_" #name, \
		   __VA_ARGS__)

int __xsd_call(const char *file, int line, const char *caller,
	       enum __xsd_symbol symbol, const char *name, ...);

#endif /* XSYSTEMD_H */
