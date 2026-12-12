.. SPDX-License-Identifier: GPL-3.0-or-later

============
Installation
============

This document describes how to build and install smentlcd on Ubuntu 26.04,
including Ubuntu 26.04 Server and Ubuntu 26.04 Server (minimal).

.. caution::

	After installation, complete these steps before running smentlcdctl:

	- Log out and log back in so the ``smentlcd`` group membership takes
	  effect.
	- Unplug and replug the device if it's already connected so the udev
	  rule applies.

Quick Installation
==================

Run all installation commands at once:

.. tabs::

	.. code-tab:: shell HTTPS

		sudo apt install git autoconf libtool gcc make cmake \
				 libudev-dev libsystemd-dev && \
		git clone https://github.com/barroit/smentlcd.git && \
		cd smentlcd && \
		git -c url.https://github.com/.insteadOf=git@github.com: \
		    -c url.https://gitlab.com/.insteadOf=git@gitlab.com: \
		    submodule update --init && \
		cat patch/* | patch -p1 && \
		./scripts/build-libdeflate.sh && \
		./scripts/build-libusb.sh && \
		make bootstrap && \
		make alldefconfig && \
		make -j && \
		make install && \
		make install-udev && \
		sudo usermod -aG smentlcd $USER && \
		systemctl --user enable --now smentlcd.socket

	.. code-tab:: shell SSH

		sudo apt install git autoconf libtool gcc make cmake \
				 libudev-dev libsystemd-dev && \
		git clone git@github.com:barroit/smentlcd.git && \
		cd smentlcd && \
		git submodule update --init && \
		cat patch/* | patch -p1 && \
		./scripts/build-libdeflate.sh && \
		./scripts/build-libusb.sh && \
		make bootstrap && \
		make alldefconfig && \
		make -j && \
		make install && \
		make install-udev && \
		sudo usermod -aG smentlcd $USER && \
		systemctl --user enable --now smentlcd.socket

Step-by-Step Installation
=========================

Install the required packages:

.. code-block:: shell

	sudo apt install git autoconf libtool gcc make cmake \
			 libudev-dev libsystemd-dev

Clone the repository:

.. tabs::

	.. code-tab:: shell HTTPS

		git clone https://github.com/barroit/smentlcd.git
		cd smentlcd

	.. code-tab:: shell SSH

		git clone git@github.com:barroit/smentlcd.git
		cd smentlcd

Initialize the submodules:

.. tabs::

	.. code-tab:: shell HTTPS

		git -c url.https://github.com/.insteadOf=git@github.com: \
		    -c url.https://gitlab.com/.insteadOf=git@gitlab.com: \
		    submodule update --init

	.. code-tab:: shell SSH

		git submodule update --init

Apply the submodule patches:

.. code-block:: shell

	cat patch/* | patch -p1

.. warning::

	Apply these patches before building the libraries and configuring the
	build. Don't skip this step; the build may still succeed while producing
	broken binaries.

Build the static libraries:

.. code-block:: shell

	./scripts/build-libdeflate.sh
	./scripts/build-libusb.sh

Bootstrap, configure, and build the daemon and controller:

.. code-block:: shell

	make bootstrap
	make alldefconfig
	make -j

Install the binaries and systemd(1) user units:

.. code-block:: shell

	make install

``make install`` copies smentlcdd and smentlcdctl to ``$HOME/.local/bin`` and
installs smentlcd.service and smentlcd.socket under
``$HOME/.config/systemd/user``.

Install the udev rule and create the ``smentlcd`` group:

.. code-block:: shell

	make install-udev

``make install-udev`` writes /etc/udev/rules.d/39-smentlcd.rules, creates the
``smentlcd`` group, and reloads udev rules using sudo(8).

Add your user to the ``smentlcd`` group:

.. code-block:: shell

	sudo usermod -aG smentlcd $USER

Enable and start the user socket:

.. code-block:: shell

	systemctl --user enable --now smentlcd.socket

Verification
============

After logging back in (and replugging the device if it was already connected),
add ``$HOME/.local/bin`` to PATH if it isn't already included:

.. code-block:: shell

	export PATH=$HOME/.local/bin:$PATH

Query the device status:

.. code-block:: shell

	smentlcdctl stat

Uninstallation
==============

From the repository root, disable the socket, stop the service, and remove the
binaries and systemd(1) user units:

.. code-block:: shell

	make uninstall

Remove /etc/udev/rules.d/39-smentlcd.rules and delete the ``smentlcd`` group
using sudo(8):

.. code-block:: shell

	make uninstall-udev
