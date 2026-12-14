# Reference corpora

| Corpus | Cases | Reference mean | Use |
| --- | ---: | ---: | --- |
| Korf50 | 50 | 100.78 | Development / tuning |
| DeepCubeA holdout | 100 | 88.47 | Initial external evaluation |
| DeepCubeA reserve | 396 | 89.65 | Additional independent evaluation |
| DeepCubeA full | 496 | 89.41 | Reproduction of public test set |

DeepCubeA data source: [pinned upstream test file](https://github.com/forestagostinelli/DeepCubeA/blob/919489f14ecbbc80dc1bf1539ac0a462ffaca7c5/data/puzzle24/test/data_0.pkl), Git blob `41a6362ef81e5c2b43640b7a0039c43bfb09d9c6`. See [Agostinelli et al., Nature Machine Intelligence 1, 356–363 (2019)](https://doi.org/10.1038/s42256-019-0070-z), Table 4: optimal PDB reference mean 89.41. The upstream reference paths have mean 89.41129. All 496 paths were replayed successfully after converting the tile labels and move convention. Optimality is attributed to the published PDB reference; this project has not independently re-proved all 496 optima.

No duplicate exact boards within DeepCubeA or between it and Korf50. The initial 100 are selected by sorting unsigned 32-bit FNV-1a of the converted board bytes (tie-break source index), taking the first 100 and restoring source order; remaining cases are in source order. The split was fixed before running the new solver. Do not select hyperparameters based on the reserve results if using them as independent final evaluation. The full corpus overlaps both subsets and must not be counted as a separate independent sample.

The 1996 Korf/Taylor ten boards are already included in Korf50; they do not provide an additional independent dataset.

`deepcubea_reference_paths.csv` stores source IDs, split IDs, normalized reference paths and boards. `deepcubea496.txt`, `deepcubea100.txt` and `deepcubea396.txt` use the solver's existing corpus format. [Upstream MIT license](DeepCubeA-LICENSE.txt).

```sh
python3 tools/validate_corpora.py
./build/puzzle24 bench --pdb 6666 --adaptive --compact --packed-pdb --nodes 3000000 --seconds 10 --corpus benchmarks/deepcubea100.txt --count 100
```

## Protocol v2

See [PROTOCOL_V2.md](PROTOCOL_V2.md) for updated competitive goals and corpus roles. `own_uniform100.txt` is an explicitly fixed, reproducible, newly generated solvable stress corpus with unknown optimum (-1). The full DeepCubeA496 baseline is a comparison, not an untouched holdout after evaluation.

## Fresh100 (2026-12-14 research snapshot)
[frozen fresh_uniform100.txt](https://github.com/Neogr1/24-Puzzle/blob/c4bd45c2ea85b158a217d6c75cb9789980676753ba000dbbe656c7c39b2432f5/benchmarks/fresh_uniform100.txt) on research branch: 100 unique uniform-solvable stress boards, xorshift32 seed0x3b6e91a7, rejection-sampled Fisher-Yates, swap tiles0/1 for odd parity; excludes all646 original boards. Frozen before [Warm2 vs Wide](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310), optima unknown (-1). Not an exact-length benchmark; no longer untouched for future tuning. The same frozen corpus is retained in main at `fresh_uniform100.txt`; the link identifies the tested snapshot.

## Holdout100 (2026-12-14)
`holdout_uniform100.txt`: 100 newly frozen solvable boards, xorshift32 seed0x8c241dec, rejection-sampled Fisher-Yates and parity correction by swapping tile0/1; exclude Korf50, DeepCubeA496, Own100 and Fresh100 (746 prior boards). Known optimum -1. Frozen before runs49185230734 and49185276157; use for confirmation only, not further tuning. Public DeepCubeA100 is a subset of already used public boards, not independent holdout.
