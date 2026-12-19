/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef PRINT_H
#define PRINT_H

#include <errno.h>
#include <stddef.h>

#include "attr.h"
#include "compiler.h"
#include "cpp.h"

extern char *strerror(int errnum);
extern const char *libusb_strerror(int errcode);
extern const char *stbi_failure_reason(void);

/**
 * pr_set_sink() - Install an output sink for non-fatal output.
 * @write_fn: Write callback for formatted lines, or %NULL to restore the
 *	      default synchronous writer.
 * @flush_fn: Optional callback invoked by die*() before writing the fatal
 *	      message synchronously.
 *
 * Process-terminating paths (die*(), BUG(), BUG_ON()) always write through the
 * default synchronous writer.
 *
 * Context: Not thread-safe; install before concurrent logging.
 */
void pr_set_sink(void (*write_fn)(int fd, const void *buf, size_t len),
		 void (*flush_fn)(void));

/**
 * macro pr_debug - Write a debug message to stdout when CONFIG_DEBUG is
 *		    enabled.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_debug(fmt, ...) do {					\
	if (IS_ENABLED(CONFIG_DEBUG))				\
		__pr_debug(__func__, fmt, ##__VA_ARGS__);	\
} while (0)

/**
 * macro pr_info - Write an informational message to stdout.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_info(fmt, ...) __pr_info(fmt, ##__VA_ARGS__)

/**
 * macro pr_warn - Write a warning to stderr.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_warn(fmt, ...) __pr_warn(NULL, fmt, ##__VA_ARGS__)

/**
 * macro pr_warn_errno - Write a warning with the current errno description.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_warn_errno(fmt, ...) pr_warn_errno2(errno, fmt, ##__VA_ARGS__)

/**
 * macro pr_warn_errno2 - Write a warning with the description of @e.
 * @e: Error number.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_warn_errno2(e, fmt, ...) __pr_warn(strerror(e), fmt, ##__VA_ARGS__)

/**
 * macro pr_warn_libusb - Write a warning with the libusb error description.
 * @e: libusb error number.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_warn_libusb(e, fmt, ...) \
	__pr_warn(libusb_strerror(e), fmt, ##__VA_ARGS__)

/**
 * macro pr_err - Write an error message to stderr.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_err(fmt, ...) __pr_err(NULL, fmt, ##__VA_ARGS__)

/**
 * macro pr_err_errno - Write an error with the current errno description.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_err_errno(fmt, ...) pr_err_errno2(errno, fmt, ##__VA_ARGS__)

/**
 * macro pr_err_errno2 - Write an error with the description of @e.
 * @e: Error number.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_err_errno2(e, fmt, ...) __pr_err(strerror(e), fmt, ##__VA_ARGS__)

/**
 * macro pr_err_libusb - Write an error with the libusb error description.
 * @e: libusb error number.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define pr_err_libusb(e, fmt, ...) \
	__pr_err(libusb_strerror(e), fmt, ##__VA_ARGS__)

/**
 * macro die - Write a fatal error to stderr and exit with status 128.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define die(fmt, ...) __pr_die(NULL, fmt, ##__VA_ARGS__)

/**
 * macro die_errno - Write a fatal error with the current errno description and
 *		     exit with status 128.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define die_errno(fmt, ...) die_errno2(errno, fmt, ##__VA_ARGS__)

/**
 * macro die_errno2 - Write a fatal error with the description of @e and exit
 *		      with status 128.
 * @e: Error number.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define die_errno2(e, fmt, ...) __pr_die(strerror(e), fmt, ##__VA_ARGS__)

/**
 * macro die_libusb - Write a fatal error with the libusb error description and
 *		      exit with status 128.
 * @e: libusb error number.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define die_libusb(e, fmt, ...) \
	__pr_die(libusb_strerror(e), fmt, ##__VA_ARGS__)

/**
 * macro die_stbi - Write a fatal error with the stb_image failure reason and
 *		    exit with status 128.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define die_stbi(fmt, ...) __pr_die(stbi_failure_reason(), fmt, ##__VA_ARGS__)

/**
 * macro BUG - Write a diagnostic to stderr with the source file, line number,
 *	       and function name, then abort.
 * @fmt: printf-style format string.
 * @...: Format arguments.
 */
#define BUG(fmt, ...)							\
	__pr_bug("%s:%d,%s(): " fmt, __FILE__, __LINE__, __func__,	\
		 ##__VA_ARGS__)

/**
 * macro BUG_ON - Abort with a diagnostic if a condition is true.
 * @e: Runtime condition.
 */
#define BUG_ON(e) do {			\
	if (unlikely(e))		\
		BUG("%s is true", #e);	\
} while (0)

void __pr_debug(const char *func, const char *fmt, ...) attr_printf(2, 3);
void __pr_info(const char *fmt, ...) attr_printf(1, 2);
void __pr_warn(const char *hint, const char *fmt, ...) attr_printf(2, 3);
void __pr_err(const char *hint, const char *fmt, ...) attr_printf(2, 3);
void __pr_die(const char *hint, const char *fmt, ...) attr_printf(2, 3)
						      attr_noreturn;
void __pr_bug(const char *fmt, ...) attr_printf(1, 2) attr_noreturn;

#endif /* PRINT_H */
