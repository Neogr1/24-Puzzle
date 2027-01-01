#!/bin/bash
# Use a fresh, disposable checkout with CPU IDs 0..7 available.
set -euo pipefail
R=research/stream24
if [[ ${BUILD_DB:-0} == 1 ]];then
    g++ -O3 -march=native -std=c++20 -Isrc research/recover24/generate.cpp -lz -o gen
    mkdir -p db/6666
    printf '%s\n' 12 17 18 19 22 23 0 1 2 3 | xargs -P "${JOBS:-2}" -n 1 ./gen
fi
bash "$R/build.sh"
python3 "$R/plan.py"
coproc SOLVER { ./stream 2>stream.log; }
pid=$SOLVER_PID
exec 3>&"${SOLVER[1]}"
batch(){
    cat "$1" >&3
    local last
    last=$(awk 'NF{t=$2}END{print t}' "$1")
    until grep -q "^done $last " stream.log; do
        if ! kill -0 "$pid" 2>/dev/null;then tail stream.log;exit 1;fi
        sleep 1
    done
}
if [[ ${FROZEN:-0} = 1 ]];then
    cp "$R"/{base,selected,faster,order}.cfg .
    batch "$R/pairs.txt"
    python3 "$R/study.py" frozen combine | tee frozen.log
    python3 "$R/factor.py" combine | tee factor.log
    echo 'stop stop stop' >&3
    wait "$pid"
    exit
fi
batch "$R/pilot.txt"
python3 "$R/study.py" pilot combine > pilot.log
batch "$R/curves.txt"
python3 "$R/study.py" curves combine > curves.log
batch "$R/pairs.txt"
python3 "$R/study.py" combine | tee paired.log
python3 "$R/factor.py" combine | tee factor.log
python3 "$R/probe.py" | tee progress.log
echo 'stop stop stop' >&3
wait "$pid"
