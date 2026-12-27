.. SPDX-License-Identifier: GPL-3.0-or-later

========================
ANSI Terminal Formatting
========================

include/ansi.h provides ANSI escape codes for terminal text formatting.

Formatting Codes
================

Each color group defines black, red, green, yellow, blue, magenta, cyan, and
white:

ANSI_RESET
	Resets all formatting.

ANSI_BOLD
	Enables bold or bright intensity.

ANSI_BLACK through ANSI_WHITE
	Select standard foreground colors.

ANSI_BRIGHT_BLACK through ANSI_BRIGHT_WHITE
	Select bright foreground colors.

ANSI_BG_BLACK through ANSI_BG_WHITE
	Select standard background colors.

H() applies one to three formatting codes to a string literal:

.. code-block:: c

	H("Hello", ANSI_BOLD, ANSI_RED)

API Reference
=============

.. kernel-doc:: /include/ansi.h
