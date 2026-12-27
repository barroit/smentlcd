.. SPDX-License-Identifier: GPL-3.0-or-later

============
String Lists
============

include/strlist.h provides string lists with configurable storage and ownership.

Storage Modes
=============

Each list uses one storage mode (SL_USE_CP, SL_USE_REF, or SL_USE_SB), which
may be combined with behavior flags such as SL_RET_LEN and SL_POP_DUP.

Line Wrapping
=============

sl_read_line() splits text into lines based on a maximum display width.

The wrapping logic handles UTF-8 characters, counts wide characters as two
columns, and breaks at whitespace or recognized punctuation where possible.

SL_USE_REF isn't supported for sl_read_line(), and SL_USE_SB isn't supported for
sl_to_argv().

API Reference
=============

.. kernel-doc:: /include/strlist.h
   :symbols: strlist

.. kernel-doc:: /include/strlist.h
   :module: strlist_init_macro
   :symbols: SL_INIT_CP, SL_INIT

.. kernel-doc:: /include/strlist.h
   :symbols: SL_USE_CP,
	     SL_USE_REF,
	     SL_USE_SB,
	     SL_RET_LEN,
	     SL_POP_DUP,

.. kernel-doc:: /include/strlist.h
   :symbols: sl_init,
	     sl_destroy,
	     sl_push,
	     sl_push_back,
	     sl_pop,
	     sl_read_line,
	     sl_to_argv,
