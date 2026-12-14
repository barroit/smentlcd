// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "xsystemd.h"

#include <stdarg.h>
#include <systemd/sd-event.h>
#include <systemd/sd-json.h>
#include <systemd/sd-path.h>
#include <systemd/sd-varlink.h>

#include "compiler.h"
#include "print.h"

static int json_set_u64(va_list ap)
{
	struct sd_json_variant **v = va_arg(ap, struct sd_json_variant **);
	const char *key = va_arg(ap, const char *);
	uint64_t val = va_arg(ap, uint64_t);

	return sd_json_variant_set_field_unsigned(v, key, val);
}

static int json_set_str(va_list ap)
{
	struct sd_json_variant **v = va_arg(ap, struct sd_json_variant **);
	const char *key = va_arg(ap, const char *);
	const char *val = va_arg(ap, const char *);

	return sd_json_variant_set_field_string(v, key, val);
}

static int json_set_var(va_list ap)
{
	struct sd_json_variant **v = va_arg(ap, struct sd_json_variant **);
	const char *key = va_arg(ap, const char *);
	struct sd_json_variant *val = va_arg(ap, struct sd_json_variant *);

	return sd_json_variant_set_field(v, key, val);
}

static int json_alloc_u64(va_list ap)
{
	struct sd_json_variant **v = va_arg(ap, struct sd_json_variant **);
	uint64_t val = va_arg(ap, uint64_t);

	return sd_json_variant_new_unsigned(v, val);
}

static int json_alloc_arr(va_list ap)
{
	struct sd_json_variant **v = va_arg(ap, struct sd_json_variant **);
	struct sd_json_variant **arr = va_arg(ap, struct sd_json_variant **);
	size_t n = va_arg(ap, size_t);

	return sd_json_variant_new_array(v, arr, n);
}

static int json_dispatch(va_list ap)
{
	struct sd_json_variant *var = va_arg(ap, struct sd_json_variant *);
	const struct sd_json_dispatch_field *table = va_arg(
		ap, const struct sd_json_dispatch_field *);
	sd_json_dispatch_flags_t flags = va_arg(ap, sd_json_dispatch_flags_t);
	void *data = va_arg(ap, void *);

	(void)assert_same_type(sd_json_dispatch_flags_t, int64_t);
	return sd_json_dispatch(var, table, flags, data);
}

static int ev_default(va_list ap)
{
	struct sd_event **ev = va_arg(ap, struct sd_event **);

	return sd_event_default(ev);
}

static int ev_loop(va_list ap)
{
	struct sd_event *ev = va_arg(ap, struct sd_event *);

	return sd_event_loop(ev);
}

static int ev_add_signal(va_list ap)
{
	struct sd_event *ev = va_arg(ap, struct sd_event *);
	int sig = va_arg(ap, int);

	return sd_event_add_signal(ev, NULL, sig, NULL, NULL);
}

static int ev_add_defer(va_list ap)
{
	struct sd_event *ev = va_arg(ap, struct sd_event *);
	struct sd_event_source **src = va_arg(ap, struct sd_event_source **);
	sd_event_handler_t cb = va_arg(ap, sd_event_handler_t);
	void *data = va_arg(ap, void *);

	return sd_event_add_defer(ev, src, cb, data);
}

static int ev_add_timer(va_list ap)
{
	struct sd_event *ev = va_arg(ap, struct sd_event *);
	struct sd_event_source **src = va_arg(ap, struct sd_event_source **);
	clockid_t clk = va_arg(ap, clockid_t);
	uint64_t usec = va_arg(ap, uint64_t);
	uint64_t slack = va_arg(ap, uint64_t);
	sd_event_time_handler_t cb = va_arg(ap, sd_event_time_handler_t);
	void *data = va_arg(ap, void *);

	return sd_event_add_time_relative(ev, src, clk, usec, slack, cb, data);
}

static int ev_add_io(va_list ap)
{
	struct sd_event *ev = va_arg(ap, struct sd_event *);
	struct sd_event_source **src = va_arg(ap, struct sd_event_source **);
	int fd = va_arg(ap, int);
	uint32_t events = va_arg(ap, uint32_t);
	sd_event_io_handler_t cb = va_arg(ap, sd_event_io_handler_t);
	void *data = va_arg(ap, void *);

	return sd_event_add_io(ev, src, fd, events, cb, data);
}

static int ev_src_set_enabled(va_list ap)
{
	struct sd_event_source *src = va_arg(ap, struct sd_event_source *);
	int mode = va_arg(ap, int);

	return sd_event_source_set_enabled(src, mode);
}

static int ev_src_get_time(va_list ap)
{
	struct sd_event_source *src = va_arg(ap, struct sd_event_source *);
	uint64_t *usec = va_arg(ap, uint64_t *);

	return sd_event_source_get_time(src, usec);
}

static int ev_src_set_time(va_list ap)
{
	struct sd_event_source *src = va_arg(ap, struct sd_event_source *);
	uint64_t usec = va_arg(ap, uint64_t);

	return sd_event_source_set_time(src, usec);
}

static int vl_server_alloc(va_list ap)
{
	struct sd_varlink_server **srv = va_arg(ap,
						struct sd_varlink_server **);
	sd_varlink_server_flags_t flags = va_arg(ap, sd_varlink_server_flags_t);

	(void)assert_same_type(sd_varlink_server_flags_t, int64_t);
	return sd_varlink_server_new(srv, flags);
}

static int vl_server_add_iface(va_list ap)
{
	struct sd_varlink_server *srv = va_arg(ap, struct sd_varlink_server *);
	const struct sd_varlink_interface *iface = va_arg(
		ap, const struct sd_varlink_interface *);

	return sd_varlink_server_add_interface(srv, iface);
}

static int vl_server_bind_method(va_list ap)
{
	struct sd_varlink_server *srv = va_arg(ap, struct sd_varlink_server *);
	const char *method = va_arg(ap, const char *);
	sd_varlink_method_t cb = va_arg(ap, sd_varlink_method_t);

	return sd_varlink_server_bind_method(srv, method, cb);
}

static int vl_server_attach_event(va_list ap)
{
	struct sd_varlink_server *srv = va_arg(ap, struct sd_varlink_server *);
	struct sd_event *ev = va_arg(ap, struct sd_event *);
	int64_t prio = va_arg(ap, int64_t);

	return sd_varlink_server_attach_event(srv, ev, prio);
}

static int vl_server_listen_auto(va_list ap)
{
	struct sd_varlink_server *srv = va_arg(ap, struct sd_varlink_server *);

	return sd_varlink_server_listen_auto(srv);
}

static int vl_connect_addr(va_list ap)
{
	struct sd_varlink **vl = va_arg(ap, struct sd_varlink **);
	const char *addr = va_arg(ap, const char *);

	return sd_varlink_connect_address(vl, addr);
}

static int vl_set_timeout(va_list ap)
{
	struct sd_varlink *vl = va_arg(ap, struct sd_varlink *);
	uint64_t timeout = va_arg(ap, uint64_t);

	return sd_varlink_set_relative_timeout(vl, timeout);
}

static int vl_allow_fd_out(va_list ap)
{
	struct sd_varlink *vl = va_arg(ap, struct sd_varlink *);
	int enable = va_arg(ap, int);

	return sd_varlink_set_allow_fd_passing_output(vl, enable);
}

static int vl_push_fd(va_list ap)
{
	struct sd_varlink *vl = va_arg(ap, struct sd_varlink *);
	int fd = va_arg(ap, int);

	return sd_varlink_push_fd(vl, fd);
}

static int vl_call(va_list ap)
{
	struct sd_varlink *vl = va_arg(ap, struct sd_varlink *);
	const char *method = va_arg(ap, const char *);
	struct sd_json_variant *params = va_arg(ap, struct sd_json_variant *);
	struct sd_json_variant **reply = va_arg(ap, struct sd_json_variant **);
	const char **err_id = va_arg(ap, const char **);

	return sd_varlink_call(vl, method, params, reply, err_id);
}

static int path_lookup(va_list ap)
{
	uint64_t type = va_arg(ap, uint64_t);
	const char *suffix = va_arg(ap, const char *);
	char **path = va_arg(ap, char **);

	return sd_path_lookup(type, suffix, path);
}

int __xsd_call(const char *file, int line, const char *caller,
		 enum __xsd_symbol symbol, const char *name, ...)
{
	static int (*fns[__XSD_SYMBOL_MAX])(va_list ap) = {
		[__xsd_json_set_u64]   = json_set_u64,
		[__xsd_json_set_str]   = json_set_str,
		[__xsd_json_set_var]   = json_set_var,
		[__xsd_json_alloc_u64] = json_alloc_u64,
		[__xsd_json_alloc_arr] = json_alloc_arr,
		[__xsd_json_dispatch]  = json_dispatch,

		[__xsd_ev_default]         = ev_default,
		[__xsd_ev_loop]            = ev_loop,
		[__xsd_ev_add_signal]      = ev_add_signal,
		[__xsd_ev_add_defer]       = ev_add_defer,
		[__xsd_ev_add_timer]       = ev_add_timer,
		[__xsd_ev_add_io]          = ev_add_io,
		[__xsd_ev_src_set_enabled] = ev_src_set_enabled,
		[__xsd_ev_src_get_time]    = ev_src_get_time,
		[__xsd_ev_src_set_time]    = ev_src_set_time,

		[__xsd_vl_server_alloc]        = vl_server_alloc,
		[__xsd_vl_server_add_iface]    = vl_server_add_iface,
		[__xsd_vl_server_bind_method]  = vl_server_bind_method,
		[__xsd_vl_server_attach_event] = vl_server_attach_event,
		[__xsd_vl_server_listen_auto]  = vl_server_listen_auto,
		[__xsd_vl_connect_addr]        = vl_connect_addr,
		[__xsd_vl_set_timeout]         = vl_set_timeout,
		[__xsd_vl_allow_fd_out]        = vl_allow_fd_out,
		[__xsd_vl_push_fd]             = vl_push_fd,
		[__xsd_vl_call]                = vl_call,

		[__xsd_path_lookup] = path_lookup,
	};

	int ret;
	va_list ap;
	typeof(*fns) fn = fns[symbol];

	va_start(ap, name);
	ret = fn(ap);
	va_end(ap);

	if (ret >= 0)
		return ret;

	die_errno2(-ret, "%s:%d,%s(): %s() failed", file, line, caller, name);
}
