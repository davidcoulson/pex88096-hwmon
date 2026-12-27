#!/bin/sh
# Builds pex88096-hwmon-dkms_<version>_all.deb next to this script.
set -e
V=2026.12.27.1; cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
umask 022; chmod 755 "$T"; N=pex88096-hwmon
mkdir -p "$T/DEBIAN" "$T/usr/src/$N-$V" "$T/usr/share/doc/$N-dkms"
install -m 644 src/* "$T/usr/src/$N-$V/"; install -m 644 debian/copyright "$T/usr/share/doc/$N-dkms/"
install -m 644 debian/control "$T/DEBIAN/"; install -m 755 debian/postinst debian/prerm "$T/DEBIAN/"
sed -i "s/@VERSION@/$V/g" "$T"/DEBIAN/* "$T/usr/src/$N-$V/dkms.conf"
dpkg-deb --root-owner-group --build "$T" "${N}-dkms_${V}_all.deb"
