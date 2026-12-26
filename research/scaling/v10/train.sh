set -eu
python3 edge.py
g++ -std=c++20 -O3 -march=native train.cpp -o /tmp/learn
for i in {0..7};do taskset -c "$i" /tmp/learn 7 2 "$((73+i))" "$i" < ../v9/strong.txt & done
wait
python3 mix.py
