#!/bin/sh
# Build the Termux package and a flat apt repo (repo/)
set -e
P=data/data/com.termux/files/usr
rm -rf pkg repo && mkdir -p pkg/DEBIAN pkg/$P/bin pkg/$P/share/lxcc repo
cp alpine/start.sh alpine/shrc alpine/logo LICENSE pkg/$P/share/lxcc/
install -m 755 alpine/lxcc pkg/$P/bin/lxcc
cat > pkg/DEBIAN/control <<'CTL'
Package: lxcc
Version: 1.0
Architecture: all
Maintainer: lxcc contributors
Depends: proot, curl, tar, coreutils
Description: lxcc shell with login, powered by an Alpine userland
CTL
dpkg-deb -Zxz --root-owner-group -b pkg repo/lxcc.deb >/dev/null
cd repo
{ cat ../pkg/DEBIAN/control
  echo "Filename: ./lxcc.deb"
  echo "Size: $(stat -c%s lxcc.deb)"
  echo "SHA256: $(sha256sum lxcc.deb | cut -d' ' -f1)"; } > Packages
gzip -9kf Packages
{ echo "Date: $(date -Ru)"; echo "SHA256:"
  for f in Packages Packages.gz; do echo " $(sha256sum $f | cut -d' ' -f1) $(stat -c%s $f) $f"; done; } > ../Release.tmp
mv ../Release.tmp Release
