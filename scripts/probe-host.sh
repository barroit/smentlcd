#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

id=$(uname -s | tr '[:upper:]' '[:lower:]')
arch=$(uname -m)

case $id in
darwin)
	name="macOS $(sw_vers -productVersion)"
	;;
freebsd)
	name="FreeBSD $(freebsd-version -u)"
	;;
linux)
	. /etc/os-release
	name=$PRETTY_NAME
esac

printf '%s\t%s\t%s\n' $id $arch "$name"
