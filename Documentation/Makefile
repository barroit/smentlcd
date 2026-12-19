# SPDX-License-Identifier: GPL-3.0-or-later

sphinx-build ?= sphinx-build
sphinx-autobuild ?= sphinx-autobuild

sphinx-build += --conf-dir sphinx
sphinx-autobuild += --conf-dir sphinx

.PHONY: live html man

live:
	$(sphinx-autobuild) -q --builder html . build/html

html man:
	$(sphinx-build) -q --builder $@ . build/$@

.PHONY: distclean

distclean:
	rm -rf build
