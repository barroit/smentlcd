.. SPDX-License-Identifier: GPL-3.0-or-later

==========
User Guide
==========

smentlcd controls the SpaceMouse Enterprise LCD on Linux through the smentlcdd
daemon and the smentlcdctl controller. It claims only the LCD USB interface to
render static images and animated GIFs, leaving input handling untouched so it
coexists alongside spacenavd.

This guide covers building and installing smentlcd, preparing compatible input
images, and operating the daemon and controller.

.. toctree::
   :maxdepth: 1

   installation
   image-format
   usage
