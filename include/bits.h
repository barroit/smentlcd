/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef BITS_H
#define BITS_H

#include <stdint.h>

/**
 * macro bits_at - Build a single-bit mask.
 * @nr: Bit index in the range 0 to 63.
 *
 * Return: A uint64_t mask with bit @nr set.
 */
#define bits_at(nr) (UINT64_C(1) << (nr))

/**
 * macro bits_has_all - Test whether all bits in a mask are set.
 * @x: Value to test.
 * @mask: Bitmask to match.
 *
 * Follows subset semantics, so a zero @mask matches any @x. @mask is evaluated
 * more than once.
 *
 * Return: Nonzero if all bits in @mask are set in @x, zero otherwise.
 */
#define bits_has_all(x, mask) (((x) & (mask)) == (mask))

/**
 * macro bits_has_only - Test whether only bits in a mask are set.
 * @x: Value to test.
 * @mask: Bitmask of allowed bits.
 *
 * Follows subset semantics, so a zero @x matches any @mask.
 *
 * Return: Nonzero if no bit outside @mask is set in @x, zero otherwise.
 */
#define bits_has_only(x, mask) (((x) & ~(uint64_t)(mask)) == 0)

/**
 * macro bits_has_one - Test whether exactly one bit is set.
 * @x: Unsigned integer value to test.
 *
 * @x may be evaluated more than once.
 *
 * Return: Nonzero if exactly one bit is set in @x, zero otherwise.
 */
#define bits_has_one(x) ((x) && (((x) & ((x) - 1)) == 0))

/**
 * macro bits_count - Count the set bits in an integer.
 * @x: Integer value to inspect.
 *
 * Return: Number of set bits in @x.
 */
#define bits_count(x) __builtin_popcountll(x)

/**
 * macro bits_idxof - Get the bit index of a single-bit mask.
 * @x: Single-bit mask (must satisfy bits_has_one(@x)).
 *
 * Return: Bit index in the range 0 to 63.
 */
#define bits_idxof(x) __builtin_ctzll(x)

/**
 * macro bits_subst - Return a value with one bitmask substituted for another.
 * @x: Input value.
 * @old: Bitmask to clear.
 * @new: Bitmask to set.
 *
 * @x is not modified.
 *
 * Return: @x with @old cleared and @new set.
 */
#define bits_subst(x, old, new) (((x) & ~(uint64_t)(old)) | (new))

#endif /* BITS_H */
