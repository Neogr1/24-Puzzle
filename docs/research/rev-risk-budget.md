# Reverse budget pilot and beam witness diagnosis

Based on the Rev8 full evaluation branch (122da81). No web default change.

## Fixed versus adaptive scheduling

[Paired pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/49586420065), 20 pinned shards, Korf50 and OwnUniform100, rotating order. Compare production Warm2 at 5s to two variants with a 4.92s internal deadline for shutdown margin. Short5 uses 1.5s for Beam then at most 1.35s reverse. Risk5 updates the Beam deadline after completed passes from pass three using the incumbent minus forward bound (0.55/1.50/2.45s at gaps <=14/<=20/larger). It assigns more reverse time to a looser conditional reverse bound, clipped to 0.35–2.1s. Both spend the remainder on seeded forward search. These are hypotheses, not calibrated probabilities. No optimal labels enter scheduling. A time cap on a phase does not guarantee the phase receives that much time.

## Single-pass diagnosis

Use [Rev8 summary](https://github.com/Neogr1/24-Puzzle/actions/runs/49288509047) and [zero-aware PDB](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624). From the repository root on Linux:

~~~sh
gh run download 49288509047 -n rev8-full-phase-a-results -D results
python3 tools/export_rev8_witnesses.py results/deepcubea496_30s > witnesses.txt
g++ -std=c++20 -O3 -Isrc tests/beam_witness_trace.cpp -lz -o trace
./trace db 6 < witnesses.txt > core.csv
./trace db 7 < witnesses.txt > diverse.csv
python3 tools/score_beam_trace.py core.csv diverse.csv
~~~

One fresh pass per width with the same salt, no incumbent and no wall deadline. The observer checks the reference state after selection before truncation. It never changes scores. First drop is the first lost reference state at its original depth. Tie means equal h at the cutoff, including secondary score and hash ordering. Another shortest route may survive. The sample excludes the 42 Rev8 misses and contains only one witness per board. This is a selection-biased diagnostic, not a blind evaluation or a measurement of the full Rev8 portfolio.

### Trace results

454 verified witnesses per row. All 2,724 solutions replayed. W/T/L compares solution length to mode 6 at the same width.

| Mode | Width | Lost | Median depth of loss | Lost by 30 | Tie / +2 / +4 | Alternate optimal after drop | Exact | W/T/L |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| Core |512|385|15|349|210/175/0|0|69|—|
| Diverse |512|390|15|349|238/149/3|3|67|27/399/28|
| Core |2048|297|18|254|168/129/0|5|162|—|
| Diverse |2048|291|18|251|190/99/2|3|166|23/420/11|
| Core |8192|215|22|169|118/97/0|6|245|—|
| Diverse |8192|214|22|164|142/70/2|7|247|11/437/6|

Reserving up to 1/32 for the next layer reduces +2 losses but displaces cutoff ties. Even taking the shorter of both passes gives only 249/454 at width 8192. For the next policy experiment, measure early same-h ranking and cross-layer allocation together on independent paths.

## Pilot outcome (c3f2f14, run 49586420065)

All 450 trials solved and replay-validated. W/T/L is paired length against Warm2. OwnUniform100 has no known optimal lengths.

| Suite | Mode | Exact | Mean extra | Worst extra | Mean length | Mean s | Peak MiB | W/T/L | Over 5s |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Korf50 | Warm2 |19|1.88|6|102.66|4.982|824.012|—|49|
| Korf50 | Short5 |18|1.88|8|102.66|4.923|722.664|8/36/6|0|
| Korf50 | Risk5 |18|1.84|6|102.62|4.903|697.848|9/34/7|0|
| Own100 | Warm2 |—|—|—|103.50|4.923|818.082|—|96|
| Own100 | Short5 |—|—|—|103.38|4.874|719.062|10/83/7|0|
| Own100 | Risk5 |—|—|—|103.42|4.841|709.734|11/79/10|0|

Risk5 saves 10 moves across 150 boards vs Warm2 (20/113/17), with one fewer Korf exact match. Short5 saves 12 (18/119/13) but regresses on worst extra. Warm2 exceeded 5s by at most 32ms. Both experimental modes reserve 80ms, so strict deadline compliance cannot be attributed solely to scheduling. The small quality differences do not justify promotion or spending the public evaluation set. Keep Warm2 and Rev8 unchanged.
