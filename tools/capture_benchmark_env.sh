#!/usr/bin/env bash
# Reproducible Linux runner metadata; no dependencies beyond standard CI tools.
set -eu
echo '=== Date / commit ==='
date -u +%FT%TZ
git rev-parse HEAD
echo '=== OS / kernel ==='
cat /etc/os-release
uname -a
echo '=== CPU / affinity ==='
lscpu
grep Cpus_allowed_list /proc/self/status
echo '=== Memory ==='
free -b
for f in /sys/fs/cgroup/memory.max /sys/fs/cgroup/cpu.max; do
  if test -r "$f"; then printf '%s: ' "$f"; cat "$f"; fi
done
echo '=== Toolchain ==='
g++ --version
cmake --version
python3 --version
if test -f build/CMakeFiles/puzzle24.dir/flags.make; then cat build/CMakeFiles/puzzle24.dir/flags.make; fi
if test -f build/CMakeCache.txt; then grep -E 'CMAKE_BUILD_TYPE:|CMAKE_CXX_COMPILER:|ZLIB_' build/CMakeCache.txt || true; fi
echo '=== PDB files ==='
if test -d db; then find db -type f -printf '%p %s bytes\n' | sort; fi
