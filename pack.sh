#!/bin/sh
# Build the Termux package (lxcc.deb) and a flat apt repo (repo/)
set -e
make
P=data/data/com.termux/files/usr
rm -rf pkg repo && mkdir -p pkg/DEBIAN pkg/$P/bin pkg/$P/share/lxcc repo
cp lxcc.img LICENSE pkg/$P/share/lxcc/
cat > pkg/$P/bin/lxcc <<'RUN'
#!/data/data/com.termux/files/usr/bin/sh
SRC=${LXCC_SRC:-/data/data/com.termux/files/usr/share/lxcc/lxcc.img}
DIR=$HOME/.lxcc; IMG=$DIR/lxcc.img
mkdir -p "$DIR"
if [ ! -f "$IMG" ]; then cp "$SRC" "$IMG"
# refresh boot + kernel only, accounts and files (sector 128+) are kept
else dd if="$SRC" of="$IMG" bs=512 count=128 conv=notrunc 2>/dev/null; fi
exec qemu-system-x86_64 -drive format=raw,file="$IMG" -nographic -rtc base=localtime
RUN
chmod 755 pkg/$P/bin/lxcc
cat > pkg/DEBIAN/control <<'CTL'
Package: lxcc
Version: 0.4
Architecture: all
Maintainer: lxcc contributors
Depends: qemu-system-x86-64-headless
Description: small standalone open source OS, run it by typing lxcc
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
