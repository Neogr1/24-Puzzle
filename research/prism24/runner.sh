#!/bin/bash
# Run from the repository root in a fresh disposable working copy.
set -euo pipefail
R=research/prism24
if [[ ${BUILD_DB:-0} = 1 ]]; then
    g++ -O3 -march=native -std=c++20 -Isrc research/recover24/generate.cpp -lz -o gen
    mkdir -p db/6666
    printf '%s\n' 12 17 18 19 22 23 0 1 2 3 | xargs -n 1 -P "${JOBS:-2}" ./gen
fi
bash "$R/build.sh"
python3 "$R/data24.py"
python3 "$R/width.py" prep
cp "$R"/*.cfg research/vector24/{chosen,check}.cfg .
# Keep the PDB warm while preparing the second-stage inputs.
coproc SOLVER { ./prism 2>prism.log; }
pid=$SOLVER_PID
exec 3>&"${SOLVER[1]}"
send_batch(){
    cat "$1" >&3
    local name
    name=$(awk 'NF{t=$2}END{print t}' "$1")
    until grep -q "^done $name " "$log"; do
        if ! kill -0 "$pid" 2>/dev/null; then tail "$log"; exit 1; fi
        sleep 1
    done
}
log=prism.log
send_batch "$R/start.txt"
python3 "$R/learn.py" combine
cmp learned.cfg "$R/learned.cfg"
python3 "$R/extend.py" prep
send_batch "$R/dev.txt"
echo 'stop stop stop' >&3
wait "$pid"
coproc SECOND { ./wengine 2>window.log; }
pid=$SECOND_PID
exec 3>&"${SECOND[1]}"
log=window.log
send_batch "$R/new.txt"
python3 "$R/choose.py" combine
send_batch "$R/compare.txt"
python3 "$R/validate.py" prep combine
send_batch "$R/end.txt"
send_batch "$R/web.txt"
python3 "$R/retest.py" prep
send_batch "$R/second.txt"
python3 "$R/retest.py" bounds combine
send_batch "$R/check2.txt"
python3 "$R/repeat.py" prep
send_batch "$R/repeat.txt"
echo 'stop stop stop' >&3
wait "$pid"
python3 "$R/audit.py" combine | tee new-report.log
