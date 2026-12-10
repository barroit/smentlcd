/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef XSYSTEMD_H
#define XSYSTEMD_H

#include <systemd/sd-json.h>

enum __xjson_symbol {
	__xjson_set_u64,
	__xjson_set_var,

	__xjson_alloc_u64,
	__xjson_alloc_arr,

	__XJSON_SYMBOL_MAX,
};

#define xjson_set_u64(v, key, val) \
	__xjson(json_set_u64, v, key, (uint64_t)(val))

#define xjson_set_var(v, key, val) __xjson(json_set_var, v, key, val)

#define xjson_alloc_u64(v, val) __xjson(json_alloc_u64, v, (uint64_t)(val))

#define xjson_alloc_arr(v, arr, n) __xjson(json_alloc_arr, v, arr, (size_t)(n))

#define __xjson(name, ...) \
	__xjson_call(__FILE__, __LINE__, __func__, __x ## name, #name, \
		     __VA_ARGS__)

int __xjson_call(const char *file, int line, const char *caller,
		 enum __xjson_symbol symbol, const char *name, ...);

#endif /* XSYSTEMD_H */
