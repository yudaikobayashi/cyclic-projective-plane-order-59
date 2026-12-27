#!/bin/bash
# GPU lock shared by the jobs on one machine: lock.sh get <planned minutes> / lock.sh put
# In the original run the lock directory was an absolute path on the author's PC; here it is
# $GPU_LOCK, or gpu.lock next to this script.
LK="${GPU_LOCK:-$(cd "$(dirname "$0")" && pwd)/gpu.lock}"
if [ "$1" = get ]; then
  until mkdir "$LK" 2>/dev/null; do sleep 30; done
  echo "cyclic plane n=59 GPU search, started $(date '+%Y-%m-%d %H:%M:%S'), planned ${2:-5} min" > "$LK/owner.txt"
  echo locked
else
  rm -rf "$LK"; echo released
fi
