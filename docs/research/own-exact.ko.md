# 자체 정확 거리 데이터 구축

[문서 목차](../README.md) | [English](own-exact.en.md)

외부 모델이나 공개 DeepCubeA 풀이 경로를 학습에 사용하지 않고 자체 정확 거리 레이블을 확보합니다. 입력은 비역행 무작위 이동 40/80/160회 각 40개, 균일 무작위 24개로 총 144개입니다. Korf50·DeepCubeA496·OwnUniform100과 중복되지 않도록 생성하며 seed 0x24eac7, 입력 manifest 및 SHA-256을 풀이 전에 보존합니다. 무작위 이동 횟수는 최적 거리와 같지 않으며 walk 데이터는 균일 무작위 분포가 아닙니다.

[구축 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-exact-labels.yml)는 기존 Grouped OPEN 모델, 단일 CPU 고정, 보드당 30초·500만 레코드를 사용합니다. 경쟁 성능 측정이 아닌 레이블 구축입니다. 실패/미증명 입력까지 모두 기록합니다. 솔버가 하한과 재생 검증 길이가 같음을 증명한 경로만 레이블로 사용합니다(독립적인 두 번째 솔버의 증명은 아님). 최적 경로의 모든 접미 상태도 최적 거리 레이블을 얻습니다. 탐색 전 stratum별 약 60/20/20으로 train/validation/test를 분리하고, 분할 간 중복 상태, 다른 분할의 원본 상태(미증명 포함), 목표 상태 및 기존 평가 입력은 제거합니다. 난이도별 증명 성공률 및 누출 제거 수를 기록합니다. 증명 가능한 쉬운 입력으로 편향될 수 있으므로 균일 무작위 일반화 성능은 따로 검증합니다. Test는 학습/튜닝에 사용하지 않습니다.

직접 실행한 로컬 fixture: 빈 제외 목록으로 144개 코호트 2회 생성, manifest 동일. 알려진 얕은 경로 3개로 레이블 추출·중복 제거 검증, train/validation/test 출력 1/1/0개. 전처리 테스트이며 실제 5×5 전체 레이블 구축 결과는 아직 없습니다.

다음: 정확 학습 레이블에서 PDB 잔차 분포를 측정하고, 증분 갱신 가능한 변위/그룹 충돌 특징 및 소형 CPU 순위 모델을 개발합니다. 비허용적 예측값은 탐색 순서에만 사용하고 가지치기 및 증명에는 사용하지 않습니다. 검증 데이터에서 후보를 선정한 후 고정하여 test 및 경쟁 코퍼스에서 평가합니다.

## 완료 결과 및 독립 재검증 (2026-12-07)

[Run 47677073129](https://github.com/Neogr1/24-Puzzle/actions/runs/47677073129), artifact 15999413242, commit ee0e1030. 144/144 해결, 107/144 최적성 증명. walk40/80/160/uniform 증명 수 40/40, 40/40, 26/40, 1/24. 분할 간 중복 상태 100개 제거. 평균 탐색 8.158초, 최대 RSS 966.848 MiB, PDB 로딩 제외. 실행 환경 원본은 artifact results/environment_*.txt 및 *.time에 보존.

직접 샌드박스 Python 검증 완료: `/mnt/data/github-actions-artifact-15999413242.zip`에서 SHA256, manifest 전체 144개 커버리지, 모든 경로 replay, 증명 하한 일치, 4923개 레이블의 최적 경로 접미 거리 및 분할 간 중복 없음 확인. 별도 솔버로 최적성을 재증명한 것은 아님. 실행 종료, 장기 로컬 프로세스 없음. [분할 통계 CSV](../../benchmarks/own_exact_split_summary.csv). 거리 80 이상 train/validation/test 11/15/0개로 어려운 입력 평가에 부족. MD 잔차만 측정했으며 PDB 잔차는 미측정. 다음 작업은 실제 PDB 특징 추출 및 독립 hard cohort 확충; test를 튜닝에 사용하지 않음.

## 잔차 학습 pilot (2026-12-08)

30초 기준선/paired/기존 epoch run 47944662325/47944662139/47943155081은 신규 완료 artifact가 없어 중복 실행하지 않음. 독립 과제로 자체 label artifact 15999413242를 다시 다운로드 (로컬 ZIP SHA256 b37fbe43b0299fa90a7da57d56a438bb5fffb3e07de040610c72b4d6d75e98b6)하여 train 3064 / validation 964만 사용. test 895는 학습/튜닝/평가하지 않음. 12개 feature schema 중 PDB 항목은 MD 또는 0으로 대체한 LC-only fixture; 실제 PDB 결과 아님. ridge lambda .001/.01/.1/1 중 validation MAE 기준 1 선택. Validation LC MAE 4.9751→3.4067, RMSE 6.9765→4.1816, hard d>=60 86개 MAE 11.1163→4.7935. 그러나 611/964 과대평가(허용성 없음), 동일 h의 다른 최적 거리 sibling 비교 187쌍에서 80 correct/69 wrong/38 ties (tie-adjusted 52.94%, baseline 50%). 낮은 MAE만으로 검색 개선을 주장할 수 없으며 sibling sample은 선택 편향/상관성이 있음. [CSV](../../benchmarks/exact_residual_lc_pilot.csv). 직접 Python3.13.5, AMD EPYC 9V74 Linux6.18.64 x86_64, 단일 프로세스, affinity 미고정, 학습/검증 0.87s/99688KiB RSS, exit0, /mnt/data/residual-rd/pilot.json 및 pilot.log. 재현: python3 tools/train_exact_residual.py labels/train.csv labels/validation.csv pilot.json --lc-fixture. 이 재현 스크립트는 추가 sibling 지표를 같이 출력.

새 [PDB feature workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-exact-residual.yml): 실제 frozen 6666 Direct의 두 대칭 방향 additive sum 및 그룹별 residual 통계, LC, MD, misplaced, blank distance를 4028개 exact row에서 추출. 허용성/짝수 잔차, 보드/중복, full eval 일치 검증. 동일 ridge 학습/validation, MAE와 same-h sibling ordering 비교. Test 제외. 실제 PDB 훈련과 통합 컴파일 결과는 대기; 이 시점에서 검색 순서 통합/채택 없음. 후속: hard independent roots를 먼저 추가 생성/증명하고, ranking 개선을 검증한 다음 bounded tie-break 또는 focal 후보를 30초 paired로 평가. 예측값은 절대 proof lower bound 또는 pruning에 사용하지 않는다.

## 실제 PDB 학습 완료 / 제한적 ranking (2026-12-08)

[Run 47946488164](https://github.com/Neogr1/24-Puzzle/actions/runs/47946488164), artifact 16115384973 SHA256 69714ed9414a675fa17f45c09dd7fedf1869d3687adad847dff9dec3327a02a4 확인. train3064 validation964, test 미사용. lambda1, validation MAE 2.603734→1.979668, RMSE 4.235299→2.663102, hard60 86개 MAE 6.697674→4.172239, 555개 과대평가. same-h sibling 128쌍 77 correct/35 wrong/16 ties (66.40625% tie-adjusted). [CSV](../../benchmarks/exact_residual_pdb_pilot.csv). 학습 wall0.24s RSS20504KiB, 단일 pinned CPU Ubuntu26.04.1, 환경은 artifact. 실제 탐색 개선은 미확정.

신규 opt-in --residual-rank-stride 16: 최초 해 확보 후 16번째 후보마다 Grouped OPEN의 최상위 동일 (g,h) bucket 마지막 최대 4개에서 예측 잔차가 최소인 live/improving record를 back으로 swap. frozen ridge의 표준화 계수는 선형식으로 접어 상수 저장, 재학습 없음. h 및 g+h 인증 버킷과 pruning 변경 없음. stale/upper-pruned 후보는 +inf; 동률은 원래 LIFO 유지. 다른 실험적 bound/refinement/reclaim 조합 금지. rank_attempts/evaluated/changed 기록. 직접 C++ sampled_tie 테스트 100000회, 변경70119, ID 보존/최소 score/동률 순서 검사 성공, GCC C++20 -O3 -Wall -Wextra -Werror, wall0.35s RSS1536KiB, /mnt/data/rank-rd/test.cpp. 로컬 clone DNS 실패, 전체 통합 빌드와 paired 결과는 대기. [30초 paired workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-residual-rank-30s.yml): baseline direct5M / rank16 direct5M, Korf50+Stress30 160회 동일 입력/시간, default 유지. 30초 기준선의 10개 완료 shard (248/496 reference) 중간 replay 323/323 성공, exact190/248, mean extra0.57258, worst4, mean24.4556s. 부분집합은 전체 기준선 아님; 완료 후 별도 CSV 기록.

## Ranking 실제 탐색 완료 (2026-12-08)

Run 47948820313, artifact 16116779904 SHA-256 8c4b0794775e48c5bf7c0641728e1428bbde048ff32bd3be0496097817b3ada2; 160/160 replay. Korf50 exact21/50 both, extra1.76 both, worst6 both, W/T/L0/50/0, rank_evaluated93271320, rank_changed18010607. Stress30 mean100.433→100.50, W/T/L0/29/1. [CSV](../../benchmarks/residual_rank_30s_summary.csv).
예측 MAE 개선과 검색 이득은 별개. 현 tie-break 미채택. hard label 및 pairwise objective 연구는 후속, 기존 모델 유지.

## Hard exact cohort extension (2026-12-08)

Separate from 30s product evaluation: seed 0x24eac8, 40 nonreverse walks160, 40 walks240, 40 uniform solvable permutations, no reference length assumed. Exclude goal, all 646 frozen benchmark boards, previous 144 roots and all 4923 exported labels from artifact15999413242 (run47677073129, SHA256 b37fbe43b0299fa90a7da57d56a438bb5fffb3e07de040610c72b4d6d75e98b6 locally checked). Unique exclusion count5607. Independently locally regenerated120 roots from verified artifacts; hash a174cbc88ba2af0dec6f18ccb6c171b7b8b4089f50e814f6aee4590f7820c09a, MD means52.15/61.15/78.75, 72 train/24 validation/24 test fixed before solving, no duplicates/public/old-state overlap. Remote generator asserts hash/count, stores manifest and checksum. Walk length is not an optimum. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-hard-labels.yml): 12 shards ×10 roots, one pinned CPU, 120s per root, packed32M dense reclaim20, branch stats, resource target2GiB measured not enforced. Proof only when solver certificate lower=path length and independent path replay passes; unresolved roots retained, no label from them. Extract exact suffixes only, exclude all previously exported labels and previous roots across splits, drop cross-split suffixes and foreign split roots as existing extractor. Report >=60/80/100 counts and max by split. No model training yet; labels may be biased toward certifiable roots. Repeated prior state exclusions ensure no overlap with exported old labels, not all latent discarded suffixes. CI integration pending; no assumptions on number of proofs.

한글 요약: 평가와 별도의 120초 정확 거리 레이블 구축이며, 새로운 모델 성능으로 집계하지 않음. 미증명 데이터도 manifest 및 결과에 보존.

## Hard cohort completed / pairwise residual ranking (2026-12-08)

Run48058337887 artifact16172595846 SHA256 793567b78b5abbe50071a156ef96fc31e7f65754e655dc6fedd045378d735ffb independently checked. Replay120/120, certificate73 (walk160=37, walk240=30, uniform=6), 5292 exact suffix labels independently reconstructed/checked; all six old/new split state sets pairwise disjoint. New train3356 validation959 test977; combined6420/1923/1872=10215. New >=80 labels180/21/55, >=100 5/0/0; certification bias remains (uniform6/40, none in new uniform validation/test roots). No independent mathematical proof beyond solver certificates and path replay. Test label counts and overlap only, no model evaluation.

Local preliminary LC fixture (NOT actual PDB): reuse feature definition from train_exact_residual, MD/LC and zero residual placeholders. Train6420, same-h differing exact-distance sibling pairs1293, validation1923/pairs372, new validation959/pairs185. Fit normalized ridge residual plus pair-difference squared error alpha in {0,.5,2}, lambda in {.001,.01,.1,1}; train-only scaling. Choose by pooled validation tie-adjusted sibling accuracy, then pooled MAE; comparator lowest validation MAE among alpha0. LC baseline validation MAE5.82215, hard80 MAE14.22222, accuracy50%. Ridge lambda.001 alpha0 MAE3.01335, hard80 MAE4.18748, accuracy62.09677%; pair-selected lambda.1 alpha2 MAE3.08136, hard80 MAE3.55193, accuracy66.39785% (210 correct/74 ties/88 wrong). New validation rank62.70270→69.72973%, hard80 MAE2.33984→1.62943 (n21). Overpredict1146/1923, cannot use for admissible pruning. Related siblings along certified paths not an unbiased search sample; validation selected, not test. [CSV](../../benchmarks/hard_rank_lc_pilot.csv). Local script tested with NumPy, OPENBLAS_NUM_THREADS=1. [Actual PDB workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-hard-rank.yml) retrieves frozen old/new artifacts and same actual6666 features for train/validation only, verifies counts and no overlap, fits 12 candidates, saves weights and metrics. No test access, no solver integration until actual PDB results. Previous residual rank search was rejected; ranking improvement alone is not solution-quality improvement.

한글 요약: 신규 정확 거리 확보, LC 예비 순위 개선, 실제 PDB 검증 대기. 테스트 미평가 및 하한 사용 금지.
