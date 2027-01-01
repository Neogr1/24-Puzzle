# 개발 로드맵

## 현재 단계 (2027-01-01)

[경로 학습 모델 34와 33의 5초 비교](research/trajectory/README.md)에서 새 순열 80개는 4승 75무 1패, 잔여 36개는 9승 27무, 공개 진단 12개는 11무 1패였다. 34는 실험용으로 두고 웹은 33을 유지한다.

[12월 16~21일의 실험과 후속 집계](docs/research/dec16-21.ko.md)

[33번까지의 연구와 병목](docs/research/early33.ko.md) · [정식 평가 절차](research/transfer/PROTOCOL.md)

| 단계 | 상태 | 근거와 다음 작업 |
|---|---|---|
| 공개 496개와 Korf 50개 반복 검증 | 통과 | 32번과 33번 모두 5초 제한에서 세 번 전부 최적 길이에 도달 |
| 웹 테스트 | 33번 연결 | 기본 5초, 누락된 거리표 생성 및 메모리 재사용 지원 |
| 새 순열에 대한 일반화 | 미달 | 32번 독립 표본 298/320, 33번 개발 표본 227/240. 서로 다른 입력이므로 직접 비교하지 않는다. |
| 실패 원인 분석 | 진행 중 | [빈칸 첫 방문 비용과 탈락 점수 분석](research/survival/access.ko.md)에서 기존 50개 설정이 놓친 9개 중 4개를 추가 복구했다. 이후 34번의 평가식으로 2개를 더 복구해 여러 설정을 합쳐 3개가 남았다. 다음 과제는 같은 시간 안에 순열 성적을 개선하는 것이다. 2,000개 정식 검증은 아직 진행하지 않았다. |
| 최적 거리 110수 이상 난제 200개 | 보류 | 일반화 통과 후 시작한다. |

아래는 이전 목표와 실험 당시의 판단을 보존한 기록이다. 최신 평가에는 위 절차를 적용한다.

## 이전 목표와 실험 기록

최종 목표: 자체 모델로 DeepCubeA의 해 품질 및 탐색 효율을 능가. 공개 참조 코퍼스 최적 길이 ≥99%, 평균 초과 ≤0.02회, 최대 ≤2회, 평균 탐색 ≤5초, 100% 해결. [평가 규격](benchmarks/PROTOCOL_V2.md).

## 연구 단계 변경 (2026-12-08)

- **Phase A: 해 품질 우선.** 입력당 탐색 한도 30초를 연구 기본값으로 고정. 단일 CPU 및 peak RSS 2GiB 자원 목표 유지. 100% replay-valid 해결을 우선하고, 최적 길이 ≥97%, 평균 초과 ≤0.08, 최악 ≤4를 중간 관문으로 삼는다. 이어 동일 30초에서 ≥99%, 평균 초과 ≤0.02, 최악 ≤2 달성 목표. 속도 감소만으로 해 품질이 악화되는 후보를 채택하지 않는다.
- **Phase B: 시간 최적화.** Phase A에서 강건한 해 품질을 반복 검증한 후보를 동결하고 30/20/15/10/7/5초 비교. 최종 해 품질 기준을 보존하며 평균 탐색 ≤5초를 목표로 한다. 단계 전환은 검증 결과를 근거로 결정한다.
- 기존 5/10/20초 결과는 역사적 기준으로 보존하고, 5/10초 epoch 실험은 이미 시작했으므로 완료까지 유지. 사용자 실행 기본값 및 기존 추천 모델은 변경하지 않는다.
- 신규 30초 고정 기준선: DeepCubeA496/Korf50/OwnUniform100 총 646회. 별도의 Korf50/Stress30에서 Direct5M, Gated5M, Gated8M, Epoch8M 총 320회 paired 측정. 30초 결과를 10초 결과와 섞어 알고리즘 개선으로 보고하지 않는다.

## 당시 기준

- 당시 5초 후보 Guard100, DeepCubeA496 exact365/496(73.59%), mean extra0.589, worst4, mean4.948s, max4.980s, peak RSS615.773MiB, 496/496 solved. [paired run49208710223](https://github.com/Neogr1/24-Puzzle/actions/runs/49208710223). 최종 목표 exact≥492/496, 현재127개 추가 최적 길이 일치 필요; 평균 초과 0.02까지 큰 개선 필요. Phase A 30s 중간 관문 미달, Phase B 전환 보류. 30s 전체 공개 코퍼스 최신 관측 최고 Rev8 454/496(91.53%), extra0.177, worst4, [paired run49288509047](https://github.com/Neogr1/24-Puzzle/actions/runs/49288509047); 이전 Warm2 최고442/496(89.11%), extra0.226; Seed5 441/496(88.91%), extra0.230, 전체 우위 미확인. Wide256 full496 exact438/496(88.31%), extra0.238, matched Warm2 exact437/496, extra0.246; low-memory candidate, historical best Rev8 454/496 갱신. 웹 기본값 유지.
- 5초 역사적 기준: Warm2 32M, DeepCubeA496 exact360/496(72.58%), mean extra0.673387, mean error0.704371%, worst8, mean4.527656s, RSS829.648MiB. [동일 예산 비교](benchmarks/warm2_full_5s_summary.csv).
- 연구 보고: 매회 최신 최고와 신규 후보의 동일 코퍼스/예산 비교, 평균/최악 오차, exact, 시간, RSS, 분기율, W/T/L, 목표 격차를 기록. 실행 Job은 한국 시간 종료 예상 시각을 구분해 보고하고, 미측정 후보는 추정 성능을 사실로 제시하지 않는다. 미세 최적화보다 큰 개선 가능성이 있는 탐색 구조/휴리스틱을 우선한다.

- 웹 기본 선택: Warm2 32M/5초, 이전 Grouped 5M 및 최신 Packed/Dense/Reclaim/Single20/Beam 계열 선택 가능. 코퍼스/5·10·30초 분리, 최신 CSV 및 코퍼스 Docker 포함. API/옵션 단위 테스트 및 CMake/CTest 통과, Docker HTTP 통합 8개 모델 실제 실행 및 재생 검증 성공 ([run48788380074](https://github.com/Neogr1/24-Puzzle/actions/runs/48788380074)).
- 30초 공개 코퍼스 관측 최고: Warm2 exact440/496(88.71%), extra0.237903, worst4, mean22.355s, RSS1378.973MiB; Korf50 회귀로 30초 연구 추천 미변경. [집계](benchmarks/warm2_full_stall_30s_summary.csv).
- 배포 동기화: README/실행 가이드, 카탈로그/API/UI/Docker 갱신. LAN 및 PDB Named Volume 유지. ID/prefix 연구 브랜치 미병합.
- 30초 연구 추천: Grouped OPEN 6666 Dense32M+Reclaim20, DeepCubeA496 exact436/496(87.90%), certified186, mean extra0.258065, worst6, mean22.667s, peak RSS1375.387MiB. 동일 paired packed32M exact430, extra0.302419, restarts252→107, OPEN/exp1.58545→1.54758, W/T/L10/486/0. 1938회 전체 replay/branch accounting 통과. [집계](benchmarks/reclaim_full_30s_summary.csv). 이전 [packed32M 결과](benchmarks/packed32_full_30s_summary.csv), 실행 기본값 및 단시간 추천 보존. Strict 30s 초과310/496, 최대98.499ms, +250ms 초과0. 품질 목표 미달.
- 신규 30초 실험 기준: Dense32M+Single20. 반복 전체 paired 평가에서 DeepCubeA496 exact436/496, mean extra0.258065, certified184, mean22.76453s, max RSS1377.848MiB, paired two-pass exact434, extra.266129, 회수428.284→327.003s. 독립 seed80에서 용량 확대와 해 길이 전부 동률. 기존 최고 기록 및 실행 기본값 보존. [집계](benchmarks/wide_full_fresh_30s_summary.csv).
- 12+12/8+8+8 및 7665 base는 전체 품질 또는 자원 대비 이득 부족으로 미채택. 기존 7타일 파일 보존.

## 진행 중 및 다음 우선순위

1. 7656 미채택: 10초 평균 초과 1.88→2.28, RSS 964→3907MiB, 증분 비용 증가. 데이터 보존, 추가 대형 생성 보류.
2. 기존 5/10초 epoch 960회 완료: 5초 gated8M 3.40→2.44, 10초 epoch8M 2.12 vs gated8M 2.52/baseline 2.04; 채택 보류. 30초 고정 기준선 646회 완료 및 독립 replay 통과, paired 320회 완료: 30초 Korf50 gated8M 평균 초과 1.80→1.60, exact19→23, RSS965→721MiB; Stress30 소폭 개선. 독립 uniform40/high-MD40 160회 완료: 고MD 15/25/0, mean117.80→116.70; gated8M 동결 후보 전체 646회 평가 완료, 30초 연구 추천으로 채택 (기존 앱 기본값 및 5/10초 추천 미변경). 30초에서 해 품질 우선 평가하고, 6/7M·epoch 변형은 실제 결과에 따라 선별. 새 seed 반복 검증.
3. 자체 정확 거리 데이터 확충, admissible PDB 보존 및 학습 기반 노드 순서/정확 탐색 강화 우선. 496개는 고정 기준선 및 동결 후보의 평가에만 사용하고 개별 입력 튜닝 금지. 별도 신규 hard corpus로 일반화 확인.


| 과제 | 상태 | 다음 결정 |
| --- | --- | --- |
| 투영 상태 공유 하한 | [320회 비교 완료](https://github.com/Neogr1/24-Puzzle/actions/runs/47675941012), 미채택 | 평균 2.171% vs 기준선 1.835%; 기존 하한 강화 0.024%에 그쳐 잠정 보류 |
| 자체 정확 거리 데이터 | [144개 구축 실험](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-exact-labels.yml), 완료, 107/144 증명 및 4923 레이블, 독립 replay 통과 | hard120개 완료: solved120, certified73, 5292 신규 labels, 기존 합계10215, 6 splits disjoint. walk160/240/uniform 증명37/30/6. 실제 PDB pairwise residual ranking train/validation 실행; [연구 문서](docs/research/own-exact.ko.md) |
| Dual PDB | eager 및 deferred 미채택 (lazy4 2.10% vs 1.87%, lazy_all 2.76%) | [연구 문서](docs/research/dual-pdb.ko.md), 비용 대비 이득 부족으로 보류; 기본 모델 유지 |
| 7타일 Zero-Aware / 연결요소 압축 | gated 160회 완료: Korf50 RSS 964.7→689.5MiB, 해 품질 거의 동일, Stress30 소폭 악화; 저메모리 후보 유지 | [연구 문서](docs/research/component-rank.ko.md), 5s gated8M 평균 초과 3.44→2.64, 10s 2.12→2.68으로 조건부 후보; 7타일 단일 그룹 40.67억 상태 생성 완료, 7656 paired 완료/미채택, 추가 생성 보류; epoch/capacity 비교로 전환 |
| 학습 기반 잔차 | 실제 PDB validation MAE 2.604→1.980, same-h sibling 66.41%; 555/964 과대평가 | 동일 (g,h) stride16 160회 완료: Korf50 전부 동률, Stress30 1패, 미채택. combined train6420/validation1923, LC fixture ranking 62.10→66.40%, new validation62.70→69.73%, 실제 PDB 검증 완료: pairwise same-h 72.02% vs ridge67.69%, 신규70.13% vs64.77%; cheap5 features66.97%/69.13%, 추가 lookup0; 240회 완료: Korf50 exact29 동일, extra1→.96/.96, W/T/L1/49/0 각, Stress30 전부 동률; cheap64 후속 후보로 보존, 추천 유지, test untouched |
| Cut-budget integer closure / Dual cut | 8-puzzle 개선, 5×5 3타일 264 PDB 실험 추가 하한 강화 0 | [연구 문서](docs/research/cut-budget.ko.md), 3타일 구성 보류; 큰 패턴/교차 그룹의 추가 정보 이득 확인 전 대형 생성 금지 |
| 분할 Walking Distance | 12+12/8+8+8 독립 5×5 0-1 BFS 검증; uniform10000 MD 강화 3288/579, LC 강화 780/94 | 실제 full WD/PDB 감사 완료: Korf50 기존 PDB 81.50→81.54, OwnUniform100 81.84→82.04; pair hybrid는 full max 대비 1/150만 강화. 비용 대비 이득 부족, 솔버 통합 보류. |
| 순서 보존 방향별 PDB | 6타일 ordered rows 8개 테이블, depth12 검증 통과; uniform10000 LC 대비 7개 개선 | 추가 정보 부족, 현 분할 보류; 기존 6666보다 강한 하한 확인 전 통합 금지 |
| Whitmore 상한 / 구성적 풀이 | 원문 접근 불가, OEIS 205 상한 확인. 독립 12후보 구성적 solver 평균182.205/200; Korf50/OwnUniform100 1519개 checkpoint 접미 개선0 | 비상용 후보만 보존; Whitmore 알고리즘 재현 아님, 205 보장 없음 |
| 재시작 간 하한 공유 | 짧은 비역행 lookahead LC pilot: uniform10000 depth4 5136개 강화, exact12 42272 검증 통과 | 실제 6666 lookahead depth4 Korf50 81.50→82.82 (30/50 강화), uniform10000 5288 강화, 비용 21.5x. threshold proof LC 209088개 판정 일치, depth4 gap2 추가 조회 90.55% 절감. Bellman/threshold 총480회 replay 완료, Korf50 mean extra baseline1.60 vs backup2/4 1.64/1.68, look2/4 1.64/1.64. 추가 조회 비용 대비 해 품질 악화, 둘 다 미채택. 실제 threshold depth4 gap2 추가 조회 90.06% 절감, 시간7.24x 개선(전체 lookahead 대비) |
| PDB+LC 비중첩 잔차 fusion | 8-puzzle 전수181440/483840 edges, 기존 max 대비9764개, dynamic cover 대비7286개 강화 | 실제 6666 uniform10000 기존 대비1943, dynamic 대비1233 강화, 평균81.9406→82.3398. 47 cover lookup/기존 증분 재사용 최적화, synthetic100000 동일값; 160회 완료: Korf50 mean extra 동일1.56, exact23→21, worst6→4, Stress30 100.367→100.167; 증분 비용+62.32%. 최대 부모 cover만 재검사하는 exact lazy 후보 synthetic317335 edges 일치, group 조회 callback 52.80% 감소; 240회 완료: Korf50 extra1.52→1.60, exact23→20, worst6→4; Stress30 100.433→100.167. 실제 reset+sibling 0.569601→0.473797s, 16.82% 절감; 단독 미채택. reserved16M에서 lazy fusion 결합 비교 |
| 30초 레코드 한도 확대 | Gated8M→12/16M, 2GiB 목표 내 가설 | 240회 완료/replay 통과: Korf50 mean extra 1.56→1.36/1.36, exact23→24/25, worst6→4, 16M RSS1030MiB. 8M/16M 전체 paired1292회 완료: DeepCubeA496 exact383→410, extra0.5202→0.3952, restart1794→688, RSS722→1031MiB; 30초 연구 추천16M 채택 |
| 실제 탐색 분기율 | opt-in --branch-stats, 합법/비역행/중복/하한/OPEN 신규·개선, incumbent 전후 구분 | 911 합성 및 전체 paired1292회 독립 회계 통과; DeepCubeA496 OPEN/expanded 1.64868→1.66420, expanded 감소7.44%, pre 동일2.34276. 분기율과 해 품질/총 확장 함께 비교 |
| 20M/24M 용량 및 exact reserve | local 32B record fill 24M RSS1001440→751616KiB, checksum 일치 | opt-in --reserve-records, 16M baseline/reserve16M/20M/24M/reserve16M+lazy, 400회 완료: baseline/reserve16/20/24/lazy16 mean extra1.24/1.24/1.36/1.28/1.16, Stress30 lazy16 동률, 20/24M 악화; 별도 reserve 단독 채택 보류 |
| 24B exact 탐색 레코드 | 기존32B 대비25% 축소, local 200만 field roundtrip / 9 reject 통과, 32M RSS1001600→751616KiB | opt-in packed workspace, 320회 완료: packed32M vs reserved16M exact25→28, mean extra1.36→1.16, restart103→43, RSS1431MiB, stress100.10→100.033. full1292회 완료: exact411→428, extra0.3911→0.3065, restarts666→247, RSS1433MiB; 30초 연구 추천 packed32M 승격 |
| Packed index | 25-bit exact ID + 7-bit fingerprint, optional nonpower-of-two slots; local synthetic 2M keys insert/hit/miss passed | 240회 완료: Korf50/Stress30 전부 해 길이 동률, tagged/dense expanded +6.46%/+6.10%, dense RSS1361MiB; dense 후속 후보 |
| Packed rank 기반 frontier 회수 | 32M 합성 DAG 전수 mark 및 5,664,807 rank/parent 검증, remap 128MB→6MB | 240회 완료: Korf50 exact27→30/29, extra1.16→0.92/1.08, restart44→10/20, OPEN/exp1.7650→1.7228/1.7366, reclaim20 W/T/L6/44/0. Stress30 100.10→99.967. full1938회 완료: exact430→436, extra0.3024→0.2581, restarts252→107, OPEN/exp1.58545→1.54758, 646개 W/T/L18/628/0; 30초 연구 추천 Dense32M+Reclaim20 승격 |
| Grouped Potential OPEN | 기존 per-record potential 5M/10s 미채택, 32M에서 bucket score 재정렬 local 40000 pop oracle 일치, 1M×40 reweight 0.805693→0.0117478s | 240회 완료: Korf50 exact28→19/26, extra1.12→3.04/1.24, OPEN/exp1.7665→2.0098/1.9790, bound prune18.77→5.46/7.03%. 품질 악화로 미채택 |
| OPEN bucket 주소 재사용 | 합성 2,000,008 operations/890,439 pops 동치, 6회 교대 중앙값0.379527→0.375147s(1.15%) | 미통합, 성능 이득 작음; 재현 코드 보존 |
| 계측 오버헤드 및 자원 규격 | strict 초과/250ms 허용 별도, 30s Phase A 품질·RSS gate, expansions/s | 100회 완료: Korf50 off/on 전부 해 길이 동률, expanded/s848217→850883 (+0.31%, noise 가능), 계측 비용 독립 미확정; 계속 동일 계측 사용 |
| Tile-detour integer closure | 8-puzzle 181440 states/483840 edges, admissibility/consistency 통과, 114개 +2 vs fusion (0.063%) | 실제 6666 감사 완료: uniform10000 fusion82.3398→closure82.3852, 227/10000 +2, exact12 edges141084 통과, skipped0; 추가 이득 작아 검색 미통합 |
| Rank 회수 단일 순회 및 threshold | 합성6M 4회 교대 median415.254→317.297ms, probes9758501→7887902, index/OPEN order/count 동일 | 240회 완료: Korf50 extra .92→.88/.92, exact31 동일, single20 W/T/L1/49/0, 회수 시간76.033→58.310s; Stress30 전부 동률. full1292회 완료: exact431→432, extra.282258→.274194, 회수430.467→325.726s, 646개 W/T/L3/643/0, 이전 최고87.90% 미갱신. Single20 용량 실험 기준으로 사용, 기존 연구 추천 유지 |
| 회수 후 CLOSED g 캐시 | exact full-key direct map, local 2M 기록/4M 조회, false hit0 | 240회 완료: Korf50 extra .92→.96/.96, W/T/L0/49/1 각, cache22 hits492296/writes432237705, 회수 비용 증가. 미채택. 320 workspace/64 exact oracle 통과 |
| 회수 시 portfolio arm 전환 | 기존 restart 시에만 arm 전환, local 기존 정책 equivalence+trigger100010 checks PASS | 160회 완료: Korf50 exact29→28 extra1→1.12, Stress30 99.967→100.033, W/T/L0/76/4, 미채택 |
| Wide24B 레코드 | 26bit ID/24bit g, 6bit tag, 기존25bit 모드 유지. local 3M 필드/index checks PASS, 48M synthetic record+index RSS1374.875MiB | 320회 완료: Korf50 exact30/30/29/30, extra1/1/1/.92, wide48 W/T/L2/48/0, restart12→1, reclaims39→0, stress 전부 동률, 최대 RSS1867.367MiB. 전체1938회 완료 exact434/436/435, extra.266129/.258065/.262097, RSS1380.898/1377.848/1877.398MiB. 독립240회 80개 해 길이 전부 동률, wide44/48 메모리 대비 품질 이득 없음; Single20 신규 실험 기준으로 유지, Wide48 보류 |
| 최초 해 이후 고정 weight 및 trace | Single20 DeepCubeA496 pre1913.18 / total18361910.03 expanded, 대부분 개선/증명 단계. local policy 600000 checks, trace/reject PASS | 240회 완료: Korf50 exact30/4/27, extra.96/37.96/9.52, post OPEN/exp1.730/2.120/1.888, 최초 해141.74 동일, 갱신18.74/1.08/2.38; 낮은 고정 weight 미채택. 후속320회 완료: exact30/26/14/9, extra.96/1.2/3/5.4. w1.4 1s extra12.2→3.88, 5s6.04→2.24, 10s3.52→1.8, 20s 역전. 고정 모델 미채택; warm2/5/10 320회 완료: exact31/32/31/32, extra.92/.84/.88/.84, warm2 best time11.136→7.579s, 5s extra5.96→2.36, W/T/L4/75/1 전체80. Warm2 full1292회 완료: DeepCubeA496 exact438→440, extra.246→.238, worst6→4, best time5.801→3.648s; Korf50 exact31→30, extra.84→.92, 646개 W/T/L8/632/6. Stall320회 완료: Korf50 전부 exact30/extra.96, warm2보다 늦어 보류. 30초 승격 보류; 독립 5초 900회 완료: Warm2 32M Korf50 exact14→18/50, extra2.28→1.88, OwnUniform100 길이104.10→103.44, 전체31/119/0, 8M 대비 restart81→0, RSS822.488MiB; 공개496 독립 5초 992회 완료: exact336→360/496(72.58%), extra.8790→.6734, mean4.560→4.528s, W/T/L48/444/4, RSS829.648MiB. Warm2 32M을 5초 연구 최고 기준으로 선정, 30초 추천/앱 기본값 유지 |
| Incumbent corridor | 150개 기존 Warm2 해 × r4/6/8 추가100ms, 총450회 개선0 | 국소 탐색 보류, [소스](tests/corridor_pilot.cpp) 및 [집계](benchmarks/corridor_pilot_summary.csv) 보존 |
| 다중 PDB + Warm2 | 600회 완료: Korf50 extra2.04/1.96/2.16/2.44, Direct 전체5/145/0, Multi/Dynamic 악화 | Direct 후순위 조건부 후보, Multi/Dynamic 미채택 |
| 교차 버킷 학습 순위 | 450회 완료: Korf50 extra2.00/2.08/2.04, Own100 길이103.50/103.64/103.62 | Cross4/16 미채택, 실험 브랜치 미병합, [최종 집계](benchmarks/multi_cross_5s_summary.csv) |
| 대칭 탐색 다양성 및 경로 결합 | 600회 완료: Korf50 extra2.00/2.04/2.48, 경로결합 개선0/150 | 미채택, [집계](benchmarks/symmetry_portfolio_5s_summary.csv) |
| 임의 목표 landmark PDB 및 동시 양방향 탐색 | 450회 완료: Korf50 extra2.08/3.96/3.76, PDB vs LC 전체32/105/13; 실제 exact32245/edges46165 위반0 | 양방향 pilot 미채택, 신규 하한 재사용; [집계](benchmarks/target_landmark_bidir_5s_summary.csv) |
| 다중 landmark residual cover | 복구 완료450회: Korf50 extra2.00/2.16/2.04 | 미채택, [집계](benchmarks/landmark_cover_5s_summary.csv) |
| Fast maximal landmark cover | 450회 완료: Korf50 extra2.04/2.08/2.08, 실제 판정1.95~4.00x, 하한 평균 증가0.2수 내외 | 미채택, 추가 stride 조정 보류, [연구 기록](docs/research/target-landmark-bidir.md) |
| Layer Beam / Warm2 seed hybrid | 450회 완료: Korf50 extra2.00/2.40/2.48, Beam 처리량 +50.1%, RSS -21.0% | 해 품질 미채택, [집계](benchmarks/layer_beam_5s_summary.csv) |
| Beam Expanded TT / Wide | 600회 완료: Korf50 extra2.04/2.40/2.40/2.48, TT 처리량 -23.23%, 중복 제거율 약1% | 미채택, [집계](benchmarks/beam_expanded_tt_5s_summary.csv) |
| Beam learned selection | 600회 완료, Korf50 extra Warm2/Pure/RankTie/RankGlobal 2.04/2.36/1.88/1.88, 최대6/8/4/4, Own100 길이103.54/103.90/103.34/103.42 | RankTie 동결 후 공개496 및 독립 seed 검증 우선. RankGlobal higher-h 유지0, 전역 순위 효과 미검증. [집계](benchmarks/beam_learned_selection_5s_summary.csv) |
| Weighted ID cutoff | 600회 완료: Korf50 extra Warm2/RankTie/Fixed/Adaptive 2.08/1.88/1.88/1.88, Own100 103.48/103.34/103.32/103.40 | RankTie 대비 유의미 개선 없음, [연구 기록](docs/research/inversion-gate.md) |
| Online adaptive prefix search | 600회 완료, Korf50 extra2.00/1.88/3.08/2.84; Own100 103.40/103.34/104.62/104.44. Adaptive X36352/CUT22173 변경 | 품질 악화로 미채택, [집계](benchmarks/adaptive_prefix_beam_5s_summary.csv) |
| Beam Rank v2 | 전체1938회 replay 통과, 공개496 exact Warm2/RankTie/V2=352/306/334, extra0.710/0.911/0.722, worst8/6/4; Korf V2 extra1.72 | [집계](benchmarks/beam_rank_v2_full_5s_summary.csv); 저메모리 웹 후보, Warm2 기본 유지 |
| Hard same-h neighbor labels | 850 probe 완료, 정확 레이블143 (train82/val61), timeout254 제외. 재학습27개, same-h 검증 V2 66.27→66.57%, 신규 pair57.76→60.34%, MAE 악화 | [run48794960367](https://github.com/Neogr1/24-Puzzle/actions/runs/48794960367), [상세](docs/research/own-exact.ko.md). 후보 미채택, 추가 증명 및 독립 검증 우선 |
| 전역 학습 노드 순위 및 신규 추상화 | 큰 개선 후보 | 기존 저효율 모델 재튜닝보다 신규 방법 우선 |

새 후보는 동일 입력/예산의 paired 측정과 검증 후 채택합니다. 실험 상태 및 결과는 [분야별 문서](docs/README.md)에 기록합니다. 과거 로드맵은 [초기 이력](docs/history/early-roadmap.ko.md), [경쟁 목표 전환 이후](docs/history/competitive-roadmap.ko.md)에 보존했습니다.

- 2026-12-12: [RankV2 → Warm2 seed pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/48814313401): 600회, 150/500ms 초기 해 전달, 총 5초. 결과 대기, 기본 추천 유지. 배포 빌드 142.7→46.2초(해당 단계, 서로 다른 Runner); [LAN 스모크 성공](https://github.com/Neogr1/24-Puzzle/actions/runs/48813907770). PDB는 기존 볼륨/필요 시 생성, 전체 테스트는 CI 유지.

- 2026-12-12: Seed150/500 실험 600회 종료, Korf50 extra Warm2/RankV2/Seed150/Seed500 2.08/1.72/2.00/2.04; Own100 103.50/103.14/103.50/103.54. 미채택. [집계](benchmarks/rankv2_warm2_seed_5s_summary.csv). Downhill Chain Ranking 48개 학습: RankV2/Chain3/Chain4 검증 순위 68.05/75.81/77.26%, hard70.65/76.63/79.35%; [연구 문서](docs/research/chain-rank.md), [600회 검증](https://github.com/Neogr1/24-Puzzle/actions/runs/48817193146). 기본 추천 유지.

- Chain3/4 pilot 600회 완료, RankV2 대비 미미한 품질 향상과 처리량 감소. [집계](benchmarks/chain_rank_5s_summary.csv). [Cutoff4 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48821077806): h 경계 그룹만 연쇄 점수 계산, 학습 계수 유지. 기본 추천 변경 없음. PDB resident 통합 테스트 통과 및 main 병합 ([run48818845345](https://github.com/Neogr1/24-Puzzle/actions/runs/48818845345)); 최초 로딩14.94초, 이후 재사용 약0.2ms 실측.

- Cutoff4 600회 완료: Chain4와 150개 전체 해 길이 동일, RankV2 대비3/146/1, 그래프 평가 약49.5%, Korf 처리량 +5.98%. [CSV](benchmarks/chain_cutoff_5s_summary.csv). Interval4는 순위 점수 구간으로 확정 선택/제외 후보의 그래프 평가 생략. [공개496 포함 2584회](https://github.com/Neogr1/24-Puzzle/actions/runs/48825799508) 등록, 검증 대기. Warm2 기본 유지.

- Interval4 전체2584회 완료: 공개496 Warm2/V2/Cutoff4/Interval4 exact353/334/340/340, extra.722/.722/.694/.694, worst8/4/4/4. Interval4 정밀 평가21.21%, Cutoff4 대비 처리량 -0.90%, 전체646 길이 동일. Cutoff4 저메모리 연구 후보, 웹 노출 미반영. [CSV](benchmarks/chain_interval_full_5s_summary.csv). Detour/long/cycle 보정48개 실제 학습, 검증 순위 최고75.99%로 Chain4 77.26% 미달, 미채택. [Stage24/48 750회](https://github.com/Neogr1/24-Puzzle/actions/runs/48910807472) 실행, frontier 최소 h 기반 선택적 Chain4 적용. 기본 추천 유지.

- Stage24/48 750회 완료, Korf extra2.08/1.72/1.68/1.72/1.68, Own lengths103.48/103.14/103.12/103.14/103.14 (Warm2/V2/Cutoff4/Stage24/Stage48). Stage48 graph fraction17.30%/17.69%, 처리량 +6.15%/+6.06% vs Cutoff4, 품질 우위 없음. [CSV](benchmarks/chain_stage_5s_summary.csv). [Diverse3/12 750회](https://github.com/Neogr1/24-Puzzle/actions/runs/48912946721): h 경계+2 탐색 다양성 제한 할당, 기존 하한 유지. Cutoff4 웹 통합 브랜치 검증 대기, Warm2 기본 유지.

- Diverse3/12 750회 완료: Korf extra Warm2/V2/Cutoff4/Diverse3/Diverse12=2.00/1.72/1.68/1.56/1.68, Diverse3 worst4, Own103.10. Cutoff4 대비4/145/1. [CSV](benchmarks/chain_diversity_5s_summary.csv). [공개496 포함 2584회](https://github.com/Neogr1/24-Puzzle/actions/runs/48917010345) Warm2/Cutoff4/Diverse3/Mix3 교대 재시작 등록. Cutoff4 웹 PR1 통합 검증 성공 및 main 병합, 기본 Warm2 유지.

- Mix3 전체2584회 검증 완료: 공개496 exact Warm2/Cutoff4/Diverse3/Mix3=357/340/344/345, extra.698/.694/.681/.673, worst8/4/4/4. Mix3 vs Cutoff4 9/637/0 전체646. [CSV](benchmarks/diverse_portfolio_full_5s_summary.csv). Mix3 저메모리 연구 후보, 웹 미통합. [Cache18/20 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48923654380) 정확 h/LC 재평가 제거, 6/24MiB 추가, 수정된 검증 실행 대기. Warm2 기본 유지.

- Cache18/20 600회 완료: Korf 적중4.87/11.29%, EPS -13.25/-21.61% vs Mix3, 각각0/149/1. [CSV](benchmarks/mix3_cache_5s_summary.csv), 미채택. [Recent2/4 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48930072897): 현재 Pass에서 2/4 또는 2/4/6/8 이전 깊이의 확장 상태 중복 제거. [Mix3 웹 PR2](https://github.com/Neogr1/24-Puzzle/pull/2) 검증 대기, 기본 Warm2 유지.

- Recent2/4 600회 완료: Korf extra1.52 유지, Own103.06, 둘 다 Mix3 대비3/146/1, Korf EPS -16.1/-24.9%, 미채택. [CSV](benchmarks/mix3_recent_5s_summary.csv). Mix3 웹 PR2 검증 통과 main 병합. [Finish0/1 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48941866729): h<=24에서 MD 감소 연쇄 및 최대1회 우회 suffix DFS, 레이어 최대8회/128노드, 실패 시 기존 탐색 유지. Warm2 기본 유지.

- [Macro0/1 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48942587058): Finish0/1과 별개로 레이어 최대2회/256노드, h<=26 및 MD<=24, 전역 MD 단조 suffix 우선 후 최대1회 우회. 기존 Mix3 유지, 결과 대기. 두 suffix pilot 집계 이후 추가 비교 결정.

- Finish0/1 완료: Korf extra1.72/1.84 vs Mix3 1.52, Own103.56/103.70 vs103.10, 미채택. [Macro8/16 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48943110688): h=MD 및 h<=8/16, 128노드 단조 감소 suffix. 별도 Macro0/1과 유사 가설이므로 두 실행 집계까지 추가 suffix 실험 보류. Mix3 웹 main 확인, Warm2 기본 유지.

- Width pilot600회 완료: Korf Warm2/Mix3/Wide/Cycle extra2.08/1.52/1.96/1.56, Own103.56/103.10/103.38/103.10. Wide3/124/23, Cycle0/149/1 vs Mix3. 미채택. [Tail0/Tail1 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/48972520339): MD 감소 연쇄 및 최대1회 MD 증가 허용하는 제한된 suffix 탐색, 기존 하한 유지. 검증 중. Mix3 웹 PR2 병합 완료, Warm2 기본 유지.

- Tail0/1 600회 완료: Korf extra Warm2/Mix3/Tail0/Tail1=1.88/1.52/1.56/1.56, Own103.44/103.10/103.20/103.16, W/T/L0/146/4 및0/148/2 vs Mix3. 미채택. [30s 품질 비교300회](https://github.com/Neogr1/24-Puzzle/actions/runs/48975037330) 및 [timeout254개 500ms 재증명](https://github.com/Neogr1/24-Puzzle/actions/runs/48974994364) 실행. 최종 5초 목표와 앱 기본값 유지, 새 정확 레이블 확정 후 재학습 검토.

- 2026-12-13: 30초 paired300회 완료: Korf Warm2/Mix3 extra.96/1.52, exact29/21; Own102.58/103.10. Mix3 5→30초 150개 길이 전부 동일. [CSV](benchmarks/mix3_quality_30s_summary.csv). 재증명254개 중138개 신규 정확 레이블, 기존143+138=281, timeout116 제외. 54개 보정 모델 실제 학습: 확장 검증 Chain4/선택 후보74.86/75.14%, 신규 pair66.87/71.08%, 기존 pair77.26/76.35%. [Corrected/MixCorr 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49065683292) 등록, 성능 미확정. Warm2 기본/Mix3 저메모리 유지.

- Corrected/MixCorr 600회 완료: Korf exact21/50, extra1.52, Own103.10 모두 Mix3와 동일, 각각1/147/2, 미채택. [CSV](benchmarks/mix3_interaction_5s_summary.csv). [Jitter128/512 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49096248251): 첫 두 Pass 유지 후 경계 순위 점수 ±0.5/±2 변동, h 및 하한 불변. [116개 2초 재증명](https://github.com/Neogr1/24-Puzzle/actions/runs/49096186297) 등록. 검증 대기, 기본 추천 변경 없음.

- 2026-12-13: Jitter128/512 600회 완료, Korf extra Mix3/J128/J512=1.52/1.68/1.80, Own103.10/103.02/103.34. 2초 재증명116개 중39개 추가, 누적320, 미확정77 제외. [Late4/LateAlt 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49098503921) 및 별도 [이동 시퀀스 SRS 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49098565986) 병렬 등록. SRS 방향 하한 독립 감사150보드 중110개 강화, 평균 MD75.79→78.51, 기존5초 해300개에 추가500ms Greedy/SA 비교. 초기 컴파일 오류 수정 후 재실행. [연구 문서](docs/research/sequence-refinement.md). 두 계열 별도로 검증하고 동일 총시간 비교 전 생산 추천 변경 금지.

- 2026-12-13: Late4/Alt 600회 완료, Korf extra1.56/1.52, Own103.06/103.10, 미채택. SRS Greedy/SA 600회 단축0, Pair6/8 600회 단축0, 모든 역순열 후보 구간 중첩. [Pair10/12 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49101490498) 및 [Perim12/16 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49101281996) 병렬 등록. [SRS 연구](docs/research/sequence-refinement.md), [상태 공간 연구](docs/research/chain-rank.md). Warm2 기본/Mix3 저메모리 유지.

- 2026-12-13: Pair10/12 600회 및 Perim12/16 600회 Actions 집계 완료, 둘 다 해 품질 개선 없음. Pair10/12 단축0; Perim Korf50 Mix3/12/16 exact21/50, extra1.52, Own103.10 동일. 이번 조회는 CI 집계 로그 확인이며 독립 artifact 재검증은 미완료. 신규 [Targeted residual / exact subpath 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49103815359) 등록, 기존 5초 해에 추가500ms씩 적용. 기존 기본 모델 유지. [연구 문서](docs/research/sequence-refinement.md).

- 2026-12-13: Targeted repair 600회 CI 완료: Subpath 1/300(Own100 Warm2), Residual 1/300(Korf50 Warm2), 각 2수 단축. 평균 추가 5.85/11.76ms, cap0, 219 arbitrary-target BFS audit 및 Python replay 통과. [확장 실험](https://github.com/Neogr1/24-Puzzle/actions/runs/49103938044) 등록: 44/32수 구간, 64 residual 후보, 500ms 동일 예산. 독립 artifact 재검증 미완료; 생산 추천 유지.

- 2026-12-13: Wide Repair 600회 완료: Subpath 5/300, Residual 6/300, 총 22수 단축, 평균 추가 157.05/299.42ms. Mix3 Own100에서도 Subpath 1건 개선. CI 집계/재생 검증 통과, artifact 별도 검증 미완료. [양방향 repair paired 1200회](https://github.com/Neogr1/24-Puzzle/actions/runs/49105545031) 등록: 최대 5수 역방향 접미 테이블, 동일 500ms, 기존 Wide DFS와 직접 비교. 기존 추천 유지.

- 2026-12-13: 양방향 Repair 1200회 완료, 기존 Wide와 600개 paired 해 길이 모두 동일(W/T/L0/600/0), Subpath 평균165.9→175.0ms, Residual317.5→345.2ms. 미채택. [증분 Relative LC 1200회](https://github.com/Neogr1/24-Puzzle/actions/runs/49107086871) 등록: MD 차분 및 이동 축과 수직인 두 줄의 LC만 갱신, 동일 cap/시간/순서 정책, 전체 재계산 대비 검증. 기본 모델 유지.

- 2026-12-13: Incremental Relative LC 1200회 완료, W/T/L0/600/0, Subpath 평균157.52→72.28ms, Residual303.74→181.15ms, 랜덤 edge/rollback104697 및 BFS219 검증 통과. 연구 기준으로 증분 LC 채택, 제품 모델 유지. [축별 하한+canonical 실패 캐시 1800회](https://github.com/Neogr1/24-Puzzle/actions/runs/49109356876) 등록.

- 2026-12-13: Axis+Cache 1800회 완료, 모든 paired 해 길이 동일. Residual 184.41→51.24ms, 노드523638389→50753171, cache hit2624876/3536909. Subpath cache hit0, 미채택. 두 방식 합집합 7/300 개선(중복 제외), Korf27 101→99 known optimum. [Progressive/Portfolio 1500회](https://github.com/Neogr1/24-Puzzle/actions/runs/49110957464) 등록, 동일 500ms, 구간60/48 및 후보128, 순차 복구. 연구 기준은 inc_subpath 및 axis_cache_residual, 제품 유지.

- 2026-12-13: Progressive/Portfolio 1500회 완료. Progressive Subpath/Residual 각각11/300 개선, 총22수; Portfolio11/300, 총24수, Own Warm2 #69 118→114. Portfolio vs best of two previous independent repair calls W/T/L5/295/0. 추가 평균452.42ms. [Warm2 동일 총5초 450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49115060061) 등록: Warm2, 4.9s+100ms repair, 4.5s+500ms portfolio. 제품 유지.

- 2026-12-13: Warm2 동일 총5초 450회 완료, Korf50 Warm2/Repair100/Repair500 exact18/18/20, mean extra1.96/1.96/1.88, Own mean103.50/103.44/103.36. 150 paired W/T/L Repair100 6/142/2, Repair500 13/131/6. 전부 해결. 개발셋 기준 후보 승격(제품 유지). [Inline Repair 공개496 1984회](https://github.com/Neogr1/24-Puzzle/actions/runs/49116999328) 등록, Warm2/Repair500/Inline100/Inline500, 5s 동일 총 예산. 정체 시 workspace 유지하고 복구 후 기존 탐색 재개.

- 2026-12-13: 공개 DeepCubeA496 1984회 완료. Warm2/Repair500/Inline100/Inline500 exact358/355/357/347, mean extra0.690/0.673/0.698/0.730. Repair500 W/T/L15/466/15, 평균 및 최대 오차 개선이나 exact 감소; Inline100/500 미채택. [Frontier Splice 1488회](https://github.com/Neogr1/24-Puzzle/actions/runs/49119073394) 등록, visited index의 기존 prefix와 incumbent suffix를 radius0/2에서 결합. 제품 유지.

- 2026-12-13: Frontier Splice 1488회 완료. Warm2/Splice0/Splice2 exact352/350/351, mean extra0.718/0.734/0.726. Splice2 직접6개/12수 단축이나 W/T/L1/492/3, 미채택. [Direction-relaxed Repair 1200회](https://github.com/Neogr1/24-Puzzle/actions/runs/49122743573) 등록: 후반 Residual의 LRUD 고정 제약 제거, 총 길이/양 끝 상태 유지. 제품 유지.

- 2026-12-13: Direction-relaxed 1200회 완료, paired W/T/L0/600/0. 기존 constrained 유지. SRS 독립 솔버 트랙 재개: [SRS Budget Beam 450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49123626833), 초기 해 없이 방향별 예산 제한 Beam, matched SeqBeam 및 Mix3 대조. 기존 A*/Beam, SRS 독립, Repair 연구를 구분. 제품 유지.

- 2026-12-14: 독립 SRS Budget Beam 450회 완료. Mix3/SeqBeam/SRSBeam solved150/144/134, Korf exact21/19/13. 방향 제약 nonreverse 후보 약9.86% 제거, SRS 처리량/해결률 저하. [SRS Block Composition 750회](https://github.com/Neogr1/24-Puzzle/actions/runs/49127986993) 등록: 사전 계산된 1/2/4수 위치 순열, 최초 해 이전 방향제약 제거, 이후 방향별 cap과 자유 pass 교대. 기존 탐색/Repair 별도 유지, 제품 변경 없음.

- 2026-12-14: Block Composition 750회 완료. Block1/2/4 모두150/150 해결, Korf extra2.52/2.44/3.72 vs Mix3 1.52. 장블록 비용 높음, 미채택. [SRS adaptive axis 750회](https://github.com/Neogr1/24-Puzzle/actions/runs/49129220479) 및 [Mix3 width schedule 450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49129288385) 병렬 등록. 제품 유지.

- 2026-12-14: Adaptive Axis 750회 및 Mix3 Schedule 450회 완료. Adapt0/1/2/3 모두150/150 해결, Korf extra1.72/2.16/2.08/1.84, incremental 처리량 개선. Mix3 cap8/cycle 미채택. [SRS Direction Meet 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49130686436), [Mix3 Wide 450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49130728294) 병렬 등록. 제품 유지.

- 2026-12-14: Direction Meet 600회 완료, Adapt3 대비 Meet200/500 각 W/T/L0/127/23, 미채택. Mix3 Wide 450회 완료, Wide W/T/L3/147/0, 공개 [496×2 검증](https://github.com/Neogr1/24-Puzzle/actions/runs/49132886461) 등록. [SRS Hierarchical 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49132851455) 병렬 등록. 제품 유지.

- 2026-12-14: Hierarchical 600회 완료, Adapt4 W/T/L2/146/2 vs Adapt3. Mix3 Wide 공개 992회 완료, exact363/496 vs345, extra0.589 vs0.673, W/T/L22/473/1. [Selective Block 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49134782832), [Wide vs Warm2 1192회](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310) 등록. 제품 유지.

- 2026-12-14: Selective Block 600회 완료, MD shortlist8/16 처리량 증가했으나 품질 미달. Wide vs Warm2 1192회 완료, 공개 exact367/349, extra0.573/0.738, W/T/L52/423/21; fresh100 W/T/L18/78/4. Wide는 유력 5s 후보, 제품 미변경. [PPSR](https://github.com/Neogr1/24-Puzzle/actions/runs/49136444048) 별도 트랙 등록: exact permutation rewrite offline 규칙 생성, frozen1292×3 재생, Wide와 동일 5s 예산 비교300회.

- 2026-12-14: PPSR 230136 verified rules, 3876 frozen rewrites and300 equal-budget solves, zero direct gain; strict <=14 rewrite 미채택. [PDB Vector / Persistent Beam 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49137125610) 등록, 각각 및 결합 비교. Incumbent-aware Ranking 및 그룹 상호작용 모델 후속 과제. [연구 문서](docs/research/vector-persistent-beam.md). Wide 유력 후보, 정식 Warm2 유지.

- 2026-12-14: Vector/Persistent 600회 완료. VectorWide W/T/L1/149/0, PersistWide2/145/3, VectorPersist1/146/3. 단일 archive prefix 직접 개선0. [Depth Cohort 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49138419650) 등록. [PPSR Critical Overlap](https://github.com/Neogr1/24-Puzzle/actions/runs/49138360195) 3876회 완료, equal43356/strict15~22 300000 규칙, 545 neutral 적용이나 직접 단축0. [PPSR 23~30 + D4](https://github.com/Neogr1/24-Puzzle/actions/runs/49138512183) 5168회 등록. 제품 유지.

- 2026-12-14: PPSR Long30 5168회 완료, D4 150000 orbits, expanded1192048, 총1765540 rules, 직접 단축0. [Targeted Mining](https://github.com/Neogr1/24-Puzzle/actions/runs/49140782853) 등록: Korf/Own300 path에서 24~60수 단축 규칙 발굴 후 public992 path 별도 적용. Depth Cohort 600회 완료, VectorCohort direct3, W/T/L4/142/4, 미채택. [Incumbent-aware Ranking 450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49140836889) 등록. 제품 유지.

- 2026-12-14: PPSR Targeted Mining 완료, 300개 중11개/22수 단축, D4 88개 규칙의 public992 전이0. [Dynamic Repair 2976회](https://github.com/Neogr1/24-Puzzle/actions/runs/49141687886) 등록: 500ms 동일 후처리 예산으로 portfolio/slack/hybrid 비교. Incumbent-aware Ranking 450회 완료, Novel05/20 W/T/L1/142/7,4/132/14, 미채택. [Group Interaction 450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49141629833) 등록. 제품 유지.

- 2026-12-14: Dynamic Repair 2976회 완료, Portfolio/Slack/Hybrid improved13/10/11 of992, Slack/Hybrid W/T/L0/989/3,0/990/2 vs Portfolio. Group Interaction450회 완료, Flow/Access W/T/L3/137/10,3/134/13, 미채택. 다른 채팅 PPSR 제안의 중립 경로 분기 탐색을 반영한 [Neutral Beam 19380회](https://github.com/Neogr1/24-Puzzle/actions/runs/49142331048) 등록. 제품 유지.

- 2026-12-14: PPSR Neutral Beam 19380회 완료, 15조건 모두 단축0. 5/50ms 동일 1769 unique neutral, beam discard0. 범용 규칙 연구 우선순위 하향. [Wide 시간 확장 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49174056007) 및 [Wide+Repair 1788회](https://github.com/Neogr1/24-Puzzle/actions/runs/49174104445) 등록. 제품 유지.

- 2026-12-14: Wide+Repair 1788회 완료, Wide100 W/T/L4/592/0, Wide500 7/584/5. Wide100 유력 5초 후보, 정식 모델 유지. Wide 시간 확장600회 완료, 30s Warm2 우위(Korf extra0.92 vs1.32). [Wide-seeded Warm2 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49178947747), [SRS Soft Axis 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49179008893) 등록.

- 2026-12-14: Seeded Warm2 600회 완료, Seed2/5 W/T/L4/146/0,7/143/0 vs Warm2; 30s 유력 후보. SRS Soft Axis600회 완료, 0.25 penalty 모두 동률 vs Adapt0, 1.0 W/T/L2/145/3, 미채택. [Wide deadline+holdout 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49185230734), [Seeded Warm2 holdout 800회](https://github.com/Neogr1/24-Puzzle/actions/runs/49185276157) 등록. 제품 유지.

- 2026-12-14: Deadline holdout600회 완료, Guard100 0/150 >5s, W/T/L1/149/0 vs Wide. Seeded holdout800회 완료, Seed2/5 4/196/0,9/191/0 vs Warm2. Guard100 및 Seed5 유력 후보, 정식 모델 유지. [Adaptive Hybrid 750회](https://github.com/Neogr1/24-Puzzle/actions/runs/49208571102), [5초 Seeded 1984회](https://github.com/Neogr1/24-Puzzle/actions/runs/49208710223) 등록.

- 2026-12-14: 5초 Hybrid1984회 완료, Guard100 public496 exact365, extra0.589, worst4, >5s0, W/T/L48/425/23 vs Warm2; 5s 후보 유지. Adaptive Hybrid750회 완료, AdaptGap4/145/1, Seed5 4/144/2 vs Warm2, 87 seeded oracle 통과. [Cycle Filter450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49234536834), [SRS Axis Diversity600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49234765415) 등록. 제품 유지.

- 2026-12-14: Cycle Filter450회 완료, Cycle18/20 W/T/L6/139/5,4/136/10 vs Guard100; 처리량 감소, 미채택. SRS Axis Diversity600회 완료, Adapt6/7 W/T/L1/147/2,1/143/6 vs Adapt0, 미채택. [Seed5 Phase A 전체 공개992회](https://github.com/Neogr1/24-Puzzle/actions/runs/49244378521), [30초 Beam Escalation750회](https://github.com/Neogr1/24-Puzzle/actions/runs/49244320633) 등록. 제품 유지.

- 2026-12-14: [Beam Frontier Transfer 600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49247582645) 등록. Wide→Warm2 전환 시 단일 incumbent 외에 깊이별 유망 prefix를 일반 OPEN에 삽입하고 root OPEN 유지. Seed5/SpineSeed/Frontier8/Frontier32, 30s. 기존 대규모 Phase A 및 Width Escalation은 runner 대기로 지연; 17:48 KST jobs 기준 Escalation 5/20 완료,14 실행,1 대기; Seed5 full 3 실행/17 대기; Transfer1 실행/19 대기. 제품 유지.

- 2026-12-14: Escalating Width750회 완료, Wide256 Korf extra0.84/Own102.38, Wide65k 1.32/102.74, Warm2 0.88/102.54; Wide256 유력 30s 후보. Seed5 전체992회 완료 Warm2/Seed5 exact442/441, extra0.226/0.230, W/T/L2/491/3. Frontier Transfer600회 완료 SpineSeed/Frontier8/32 W/T/L2/148/0,1/146/3,3/144/3. [Tree Transplant600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49268277554), [Wide256 full992회](https://github.com/Neogr1/24-Puzzle/actions/runs/49268352541) 등록. 제품 유지.

- 2026-12-14: [Beam Ancestor Reclaim450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49272051894) 등록. 살아 있는 다음 layer의 ancestor closure만 보존하며 parent ID 재매핑; Wide256/Reclaim256/Reclaim512 동일30s 비교. 20:07 KST Tree Transplant19/20 shards 완료, Wide256 full19 실행/1 대기, 신규 실험 대기. 제품 유지.

- 2026-12-14: [Reverse-Corner PDB/Portfolio450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49274589300) 등록. 모서리 blank 기준 역방향 회전+타일 재번호화, 임의 상태의 모서리 이동 비용 차감 하한 및 incumbent의 초기 corner 이후 접미 역방향 탐색 비교. Seed5/Rev8/Rev25 30s. 20:21 KST Tree Transplant20/20 shard 완료(summary 대기), Wide256 full1 완료/19 실행, Ancestor Reclaim1 실행/19 대기. 제품 유지.

- 2026-12-14: Tree Transplant600회 완료, TreeOpen W/T/L6/143/1, TreeCover4/142/4 vs Seed5; ~1s import per case, 비용 대비 효과 작아 미채택. Wide256 full992회 완료 Wide256/Warm2 exact438/437, extra0.238/0.246, RSS765/1376MiB, mean30.006/22.405s; 저메모리 후보 유지, 전체 품질 최고442/496 미달. [Reverse-Corner Pathmax450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49278386444) 등록. 20:43 KST Ancestor Reclaim8/20 완료,12 실행; Reverse Portfolio5/20 완료,6 실행,9 대기. 제품 유지.

- 2026-12-14: Ancestor Reclaim450회 완료, 세 모델 전체150/150 해 길이 동률, Reclaim256 peak RSS 약790→616MiB, Reclaim512 폭 도달108/150. Reverse Portfolio450회 완료, Rev8/25 W/T/L15/133/2,19/121/10 vs Seed5, Korf extra0.92→0.76/0.76, Own102.50→102.28/102.36. Rev8 신규30s 후보. Sparse reverse Pathmax450회 완료, RevCorner/RevNear W/T/L3/140/7,4/141/5 vs Wide256, 처리량 감소로 미채택. [Reverse Bridge450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49288445794), [Rev8 full992회](https://github.com/Neogr1/24-Puzzle/actions/runs/49288509047) 등록. 기존 최고 full496 exact442/496 및 제품 유지.

- 2026-12-14: Reverse Bridge450회 완료, RevForce/RevBridge W/T/L1/148/1,3/143/4 vs Rev8, 전체 성능 우위 미확인, 보류. [Rev8 hyperparameter screening/confirmation](https://github.com/Neogr1/24-Puzzle/actions/runs/49295857617) 등록: 6개 변수,17개 single-factor 설정×100 개발 입력=1700, 동결 후보 최대4개×별도100개=최대400, 총 최대2100회. 22:20 KST Rev8 full19/20 완료, tuning17 실행/3 대기. 제품 유지.

- 2026-12-15: Rev8 full992회 완료, Warm2/Rev8 exact437/454, extra0.246/0.177, W/T/L21/471/4; 전체 최고91.53% 갱신. Hyperparameter2100회 완료: window4 단독 개발 Δ-0.06/확인 Δ-0.02, W/T/L1/99/0; seed3 확인 동률, 조합은 Δ+0.06. [Reverse Checkpoint/Route Union750회](https://github.com/Neogr1/24-Puzzle/actions/runs/49319135785) 등록. 00:15 KST 17 실행/3 대기. 제품 유지.

- 2026-12-15: Checkpoint/Route Union750회 완료. RevWindow4/RevSelect/RevSplice/RevBoth W/T/L2/146/2,3/144/3,3/144/3,3/144/3 vs Rev8. Route Union 직접 gain0/300, 미채택. [Reverse Beam Meeting600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49338831284), [Rev8 Uniform Confirmation600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49339023796) 등록. 01:46 KST 신규 Meeting18 실행/2 대기, uniform20 대기. 30초 전체 최고 Rev8 454/496(91.53%), 제품 유지.

- 2026-12-15: Rev8 uniform confirmation600회 완료, Fresh/Holdout Warm2 102.50/104.82 → Rev8 102.34/104.60, W/T/L21/175/4 vs Warm2. Reverse Beam Meeting600회 완료, RevBeam8/RevMeet8/RevMeet2 W/T/L1/146/3,1/146/3,0/148/2 vs Rev8, direct meeting gain0, 미채택. [Reverse Multi-Checkpoint600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49349021144) 등록, 동일30s 예산 내 서로 다른 역방향 목표를 순차 탐색. 02:32 KST 13 실행/7 대기. 제품 유지.

- 2026-12-15: Multi-Checkpoint600회 완료. RevShort4/RevMulti4/RevMulti6 W/T/L1/146/3,3/140/7,2/145/3 vs Rev8; 두 번째 reverse 목표의 직접 개선7/5건에도 전체 우위 없음. [Bidirectional Seed Portfolio600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49553184167) 등록, 초기5s를 정방향/독립 역방향으로 분할, 이후 동일 Rev8 정제. 22:38 KST 16 실행/4 대기. 제품 유지.

- 2026-12-15: Bidirectional Seed600회 완료. SeedR2/R3/R2Near W/T/L4/145/1,4/141/5,3/144/3 vs Rev8; SeedR2 Korf extra0.72 vs0.68, Own102.22 vs102.32, 소폭 혼합 성과로 정식 미채택. [Shifted reverse residual cover](docs/research/reverse-shift-residual.md) 실제 6666 감사 9086개 상태, fractional uniform1000 평균 하한82.219→82.991(341/1000 강화), integer83.363(491/1000), Korf81.50→82.50. BFS7936 및 Korf50 하한 위반0, 정수 oracle2000 통과. [Threshold gate450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49569078902) 등록, 23:55 KST 17 실행/3 대기. 기존 정식 모델 및 전체 최고 Rev8 454/496 유지.

- 2026-12-16: [Directional Integer audit](https://github.com/Neogr1/24-Puzzle/actions/runs/49570599864) 등록, 기존 tile별24 변수→방향별48 변수, LC 방향 분리 및 PDB 그룹별 inversion 하한 추가, 실제 6666+BFS witness+독립 합성 oracle 검증 예정. [Fractional→Integer Cascade600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49570945442) 등록, near fractional 미증명시 최대64노드 정수 feasibility, UNKNOWN은 prune 금지. 00:04 KST 기존 threshold gate20개 실행 중, 신규 두 실험 대기. 제품 및 최고 품질 기록 유지.

- 2026-12-16: Directional Integer audit 완료, uniform1000 scalar83.363→axis83.371→inversion83.373, 추가 효과 미미. Threshold Gate450회 완료 Gate16/64 W/T/L1/148/1,1/149/0 vs Rev8. Cascade600회 완료, Int16/64 모두0/150/0, 평가 노드 prune 약79~80%이나 해 품질 동일. 다른 작업 rev-risk-budget, beam-boundary-policy, rev8-stall-policy 검토: strict 5s deadline/early first-loss 진단 및 고정폭 Blend25 의미 있으나 end-to-end 우위 없음. 원본 브랜치 유지, 병합 안 함. [FastNear600회](https://github.com/Neogr1/24-Puzzle/actions/runs/49658795587), [First-loss proof diagnostic454개](https://github.com/Neogr1/24-Puzzle/actions/runs/49659088986) 등록. 07:05 KST FastNear19 실행/1 대기, diagnostic 대기. 기존 최고 및 정식 모델 유지.

- 2026-12-16: FastNear600회 완료, 실제 PDB 동등성53,808 통과, microbenchmark6.917→5.627μs(-18.6%), Fast16 W/T/L1/148/1 vs Rev8, Fast4 0/149/1. First-loss454 진단 완료: 297개 탈락, retained608256 중 fractional3202(0.526%), integer3661(0.602%)만 최적 길이 불가 증명, 초기40수 이내 integer0.349%. 초기 전수 cover 적용 보류. [Narrow-band PDB lookahead450회](https://github.com/Neogr1/24-Puzzle/actions/runs/49784774739) 등록, 초기 core cutoff 동일 h 후보 최대128쌍의 1/2-ply rank-only 재평가. 20:21 KST16 실행/4 대기. 제품 유지.
