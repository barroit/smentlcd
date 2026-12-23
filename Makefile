# SPDX-License-Identifier: GPL-3.0-or-later

name := smentlcd
version := 0.2.2

ifneq ($(filter extra-prereqs,$(.FEATURES)),extra-prereqs)
  $(error GNU Make >= 4.3 is required. Your Make version is $(MAKE_VERSION))
endif

MAKEFLAGS += -rRL

.DEFAULT_GOAL := build/$(name)

include mbuild/helper

users-bootstrap := alldefconfig menuconfig \
		   include/generated/build.h include/generated/features.h \
		   uninstall dev_setup_unit dev_teardown_unit dev_monitor

users-configure := build/.flags.% build/%.o build/%/entry build/t/unit/% \
		   build/$(name)% $(.DEFAULT_GOAL) \
		   install install-program dev_link_program

build/$(name):

.force:

include mbuild/bootstrap
include mbuild/kconfig

ifneq ($(or $(call need-stage,$(users-bootstrap)), \
	    $(call need-stage,$(users-configure))),)
  include build/.bootstrap

  include build/probe/cc/features
  include build/probe/ld/features

  CC := $(file <build/probe/cc/id)
  LD := $(file <build/probe/ld/id)

  USE_GCC := $(if $(filter gcc,$(CC)),y)
  USE_CLANG := $(if $(filter clang,$(CC)),y)

  SERVICE := $(if $(filter linux,$(file <build/probe/host/id)),systemd)

  ifneq ($(call need-stage,$(users-configure)),)
    include build/.configure

    include include/config/auto.conf
    include build/ctl/.cmdtree
    include build/daemon/.cmdtree
  endif
endif

include mbuild/flags
include mbuild/compile
include mbuild/command
include mbuild/executable

include mbuild/install
include mbuild/develop

ifneq ($(CONFIG_TESTS),)
  include mbuild/test_unit
  include mbuild/test_cmd
endif

include mbuild/clean
