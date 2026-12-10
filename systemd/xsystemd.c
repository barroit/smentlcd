// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "xsystemd.h"

#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>

#include "log.h"

static int set_u64(va_list ap)
{
	sd_json_variant **v = va_arg(ap, sd_json_variant **);
	const char *key = va_arg(ap, const char *);
	uint64_t val = va_arg(ap, uint64_t);

	return sd_json_variant_set_field_unsigned(v, key, val);
}

static int set_var(va_list ap)
{
	sd_json_variant **v = va_arg(ap, sd_json_variant **);
	const char *key = va_arg(ap, const char *);
	sd_json_variant *val = va_arg(ap, sd_json_variant *);

	return sd_json_variant_set_field(v, key, val);
}

static int alloc_u64(va_list ap)
{
	sd_json_variant **v = va_arg(ap, sd_json_variant **);
	uint64_t val = va_arg(ap, uint64_t);

	return sd_json_variant_new_unsigned(v, val);
}

static int alloc_arr(va_list ap)
{
	sd_json_variant **v = va_arg(ap, sd_json_variant **);
	sd_json_variant **arr = va_arg(ap, sd_json_variant **);
	size_t n = va_arg(ap, size_t);

	return sd_json_variant_new_array(v, arr, n);
}

int __xjson_call(const char *file, int line, const char *caller,
		 enum __xjson_symbol symbol, const char *name, ...)
{
	static int (*fns[__XJSON_SYMBOL_MAX])(va_list ap) = {
		[__xjson_set_u64] = set_u64,
		[__xjson_set_var] = set_var,

		[__xjson_alloc_u64] = alloc_u64,
		[__xjson_alloc_arr] = alloc_arr,
	};

	int ret;
	va_list ap;
	typeof(*fns) fn = fns[symbol];

	va_start(ap, name);
	ret = fn(ap);
	va_end(ap);

	if (ret >= 0)
		return ret;

	if (ret == -ENOMEM) {
		log_writef(STDERR_FILENO, NULL, NULL,
			   "%s:%d,%s(): out of memory", file, line, caller);
		abort();
	}

	die_errno2(-ret, "%s:%d,%s(): %s() failed", file, line, caller, name);
}
