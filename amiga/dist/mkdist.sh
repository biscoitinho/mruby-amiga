#!/bin/sh
# Build the Aminet archive: amiga/dist/out/mruby.lha + mruby.readme
#
#   AMINET_AUTHOR="Your Name" AMINET_UPLOADER="you@example.com" amiga/dist/mkdist.sh
#
# Needs: a finished `rake MRUBY_CONFIG=build_config/m68k-amigaos.rb`,
# vamos (amitools) and an Amiga LhA binary (AMIGA_LHA) to pack the archive
# natively, so file comments and protection bits are Amiga ones.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
bin="$root/build/m68k-amigaos/bin"
strip="${AMIGA_GCC:-$HOME/opt/amiga-gcc}/bin/m68k-amigaos-strip"
vamos="${VAMOS:-vamos}"
lha="${AMIGA_LHA:?set AMIGA_LHA to an Amiga LhA executable}"
: "${AMINET_AUTHOR:?set AMINET_AUTHOR}" "${AMINET_UPLOADER:?set AMINET_UPLOADER}"

version=$(sed -n 's/^#define MRUBY_RELEASE_\(MAJOR\|MINOR\|TEENY\) \([0-9]*\).*/\2/p' "$root/include/mruby/version.h" | paste -sd.)
date=$(date +%Y-%m-%d)

out="$here/out"
rm -rf "$out"
mkdir -p "$out/mruby/examples"
for b in mruby mirb mrbc; do
  "$strip" -o "$out/mruby/$b" "$bin/$b"
  chmod 755 "$out/mruby/$b"         # vamos turns the x bit into the Amiga e bit
done
cp "$here"/examples/*.rb "$out/mruby/examples/"
cp "$root/amiga/README.md" "$out/mruby/ReadMe.md"
cp "$root/LICENSE" "$out/mruby/LICENSE"
sed -e "s|@VERSION@|$version|g" -e "s|@DATE@|$date|g" \
    -e "s|@AUTHOR@|$AMINET_AUTHOR|g" -e "s|@UPLOADER@|$AMINET_UPLOADER|g" \
    "$here/mruby.readme.in" > "$out/mruby.readme"
cp "$out/mruby.readme" "$out/mruby/mruby.readme"

# pack with the Amiga LhA, running under vamos, from inside out/
cp "$lha" "$out/lha.amiga"
(cd "$out" && $vamos -C 68020 -m 8192 -q -- lha.amiga -r -x a mruby.lha mruby)
rm "$out/lha.amiga"
ls -l "$out"
