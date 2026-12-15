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
