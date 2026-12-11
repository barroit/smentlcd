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

#define xsd_json_set_u64(v, key, val) \
	__xsd(json_set_u64, v, key, (uint64_t)(val))

#define xsd_json_set_str(v, key, val) __xsd(json_set_str, v, key, val)

#define xsd_json_set_var(v, key, val) __xsd(json_set_var, v, key, val)

#define xsd_json_alloc_u64(v, val) __xsd(json_alloc_u64, v, (uint64_t)(val))

#define xsd_json_alloc_arr(v, arr, n) __xsd(json_alloc_arr, v, arr, (size_t)(n))

#define xsd_json_dispatch(var, table, flags, data) \
	__xsd(json_dispatch, var, table, (int64_t)(flags), (void *)(data))

#define xsd_ev_default(ev) __xsd(ev_default, ev)

#define xsd_ev_loop(ev) __xsd(ev_loop, ev)

#define xsd_ev_add_defer(ev, src, cb, data) \
	__xsd(ev_add_defer, ev, src, cb, (void *)(data))

#define xsd_ev_add_timer(ev, src, clk, usec, slack, cb, data) \
	__xsd(ev_add_timer, ev, src, (clockid_t)(clk), (uint64_t)(usec), \
	      (uint64_t)(slack), cb, (void *)(data))

#define xsd_ev_add_io(ev, src, fd, events, cb, data) \
	__xsd(ev_add_io, ev, src, fd, (uint32_t)(events), cb, (void *)(data))

#define xsd_ev_src_set_enabled(src, mode) __xsd(ev_src_set_enabled, src, mode)

#define xsd_ev_src_get_time(src, usec) __xsd(ev_src_get_time, src, usec)

#define xsd_ev_src_set_time(src, usec) \
	__xsd(ev_src_set_time, src, (uint64_t)(usec))

#define xsd_vl_server_alloc(server, flags) \
	__xsd(vl_server_alloc, server, (int64_t)(flags))

#define xsd_vl_server_add_iface(server, iface) \
	__xsd(vl_server_add_iface, server, iface)

#define xsd_vl_server_bind_method(srv, method, cb) \
	__xsd(vl_server_bind_method, srv, method, cb)

#define xsd_vl_server_attach_event(srv, ev, prio) \
	__xsd(vl_server_attach_event, srv, ev, (int64_t)(prio))

#define xsd_vl_server_listen_auto(srv) __xsd(vl_server_listen_auto, srv)

#define xsd_vl_connect_addr(vl, addr) __xsd(vl_connect_addr, vl, addr)

#define xsd_vl_set_timeout(vl, timeout) \
	__xsd(vl_set_timeout, vl, (uint64_t)(timeout))

#define xsd_vl_allow_fd_out(vl, enable) __xsd(vl_allow_fd_out, vl, enable)

#define xsd_vl_push_fd(vl, fd) __xsd(vl_push_fd, vl, fd)

#define xsd_vl_call(vl, method, params, reply, err_id) \
	__xsd(vl_call, vl, method, params, reply, err_id)

#define xsd_path_lookup(type, suffix, path) \
	__xsd(path_lookup, (uint64_t)(type), suffix, path)

#define __xsd(name, ...) \
	__xsd_call(__FILE__, __LINE__, __func__, __xsd_ ## name, "sd_" #name, \
		   __VA_ARGS__)

int __xsd_call(const char *file, int line, const char *caller,
	       enum __xsd_symbol symbol, const char *name, ...);

#endif /* XSYSTEMD_H */
