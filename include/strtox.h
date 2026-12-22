/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2024 Jiamu Sun <barroit@linux.com>
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef STRTOX_H
#define STRTOX_H

#include <stdint.h>
#include <sys/types.h>

/**
 * strtox_ull() - Convert a string to unsigned long long.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_ull(const char *str, int base, unsigned long long *res);

/**
 * strtox_ul() - Convert a string to unsigned long.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_ul(const char *str, int base, unsigned long *res);

/**
 * strtox_u() - Convert a string to unsigned int.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_u(const char *str, int base, unsigned int *res);

/**
 * strtox_ll() - Convert a string to long long.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_ll(const char *str, int base, long long *res);

/**
 * strtox_l() - Convert a string to long.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_l(const char *str, int base, long *res);

/**
 * strtox_s() - Convert a string to int.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_s(const char *str, int base, int *res);

/**
 * strtox_size() - Convert a string to size_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_size(const char *str, int base, size_t *res);

/**
 * strtox_ssize() - Convert a string to ssize_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_ssize(const char *str, int base, ssize_t *res);

/**
 * strtox_u64() - Convert a string to uint64_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_u64(const char *str, int base, uint64_t *res);

/**
 * strtox_u32() - Convert a string to uint32_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_u32(const char *str, int base, uint32_t *res);

/**
 * strtox_u16() - Convert a string to uint16_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_u16(const char *str, int base, uint16_t *res);

/**
 * strtox_u8() - Convert a string to uint8_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_u8(const char *str, int base, uint8_t *res);

/**
 * strtox_s64() - Convert a string to int64_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_s64(const char *str, int base, int64_t *res);

/**
 * strtox_s32() - Convert a string to int32_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_s32(const char *str, int base, int32_t *res);

/**
 * strtox_s16() - Convert a string to int16_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_s16(const char *str, int base, int16_t *res);

/**
 * strtox_s8() - Convert a string to int8_t.
 * @str: NUL-terminated string to convert.
 * @base: Numeric base, or zero for automatic detection.
 * @res: Pointer to the converted result.
 *
 * Return: Zero on success, or -1 on failure.
 */
int strtox_s8(const char *str, int base, int8_t *res);

#endif /* STRTOX_H */
