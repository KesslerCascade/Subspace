#!/bin/bash
# Builds a library from its source archive into /opt/gtk: lib.sh <url> <sha256> [meson options]
set -euo pipefail

url=$1
sum=$2
shift 2

dir=$(mktemp -d)
cd "$dir"
curl -fsSL --retry 3 -o src.tar.xz "$url"
echo "$sum  src.tar.xz" | sha256sum -c --quiet
mkdir src
tar -xf src.tar.xz -C src --strip-components=1

meson setup build src --prefix=/opt/gtk --libdir=lib --buildtype=release --wrap-mode=nodownload "$@"
ninja -C build ${JOBS:+-j$JOBS}
meson install -C build --no-rebuild --quiet
ldconfig

# the licenses, for what is distributed with them
name=$(basename "$url" .tar.xz)
mkdir -p "/opt/gtk/licenses/${name%-*}"
find src -maxdepth 1 -type f \( -iname 'COPYING*' -o -iname 'LICEN[CS]E*' \) -exec cp -t "/opt/gtk/licenses/${name%-*}" {} +

cd /
rm -rf "$dir"
