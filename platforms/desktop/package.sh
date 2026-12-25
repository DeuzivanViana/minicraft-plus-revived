#!/bin/sh
# Builds the PC version and puts it into an archive that can be unpacked and started.
# Usage: platforms/desktop/package.sh <name of the archive> [options for CMake, like -DMINICRAFT_DEV_MOD=OFF]
set -eu

name=${1:?The name of the archive is missing}
shift
repository=$(cd "$(dirname "$0")/../.." && pwd)
build=$repository/build/$name
package=$build/package/minicraft-plus

cmake -S "$repository" -B "$build" -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ "$@"
cmake --build "$build"

rm -rf "$package"
mkdir -p "$package"
strip -o "$package/minicraft-plus" "$build/minicraft-plus"
cp -r "$repository/data" "$repository/LICENSE" "$repository/Credits.md" "$package/"
cp "$repository/third_party/README.md" "$package/THIRD_PARTY.md"
tar czf "$repository/build/$name.tar.gz" -C "$build/package" minicraft-plus
echo "Created build/$name.tar.gz"
