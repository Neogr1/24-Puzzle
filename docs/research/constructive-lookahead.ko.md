# 구성적 상한 및 재사용 가능한 Lookahead 하한 (2026-12-08)

## Whitmore 조사 및 독립 구현

[OEIS A087725](https://oeis.org/A087725/internal): Ben Whitmore의 2018-01-18 상한 5×5 205, 6×6 405, 7×7 716, 8×8 1164. [원본 게시물](https://forum.cubeman.org/?q=node/view/559) 및 이전 도메인 접근 실패. [Parberry의 분할 정복 연구](https://ianparberry.com/research/15puzzle/)와 관련. 이 구현은 Whitmore 원본 알고리즘의 재현이 아님. 205는 직경 상한이지 모든 상태의 하한이나 알려진 최적 길이가 아니다.

독립적인 6가지 RRCC 순서 × 고정/MD tie 2가지. 이미 완성한 셀 고정, 한/두 타일과 빈칸 위치의 reverse multi-source BFS로 각 stage 최소 이동, 마지막 3×3 181440 exact BFS. 32 stage tables, precompute0.616s. Python 로컬 uniform200 seed241208, fixed mean202.305, MD tie198.335, portfolio182.205 max231, 18/200 >205. 평균5.556ms/입력(사전계산 제외), 모든 경로 replay. wall3.44s RSS133380KiB. 기존 frozen30s artifact16116904362의 Korf50/OwnUniform100 roots 및 기존 경로 8move checkpoint 중 MD 개선 가능1519개(490/1029)에 12개 suffix 적용: root mean179.38/180.84, 기존102.54/103.72, 개선0/150; wall7.88s RSS133312KiB. 독립 replay, 알려진 lower/reference 미만 결과 없음. 고품질 solver 통합 보류, 비상용 feasible upper bound 후보만 유지. [코드](../../tools/constructive_pilot.py), [audit](../../tools/constructive_audit.py), [CSV](../../benchmarks/constructive_pilot.csv), [suffix CSV](../../benchmarks/constructive_suffix_audit.csv). 재현: python tools/constructive_pilot.py --count 200; python tools/constructive_audit.py /path/to/github-actions-artifact-16116904362.zip. 로컬 /mnt/data/constructive-rd.

## 재시작 간 재사용 후보

기존 전역 lower와 incumbent 외에 state-specific bound를 보존할 가설. 길이 k 이하의 goal 도달은 정확 경로 길이, 그 외 모든 비역행 경로에 k+h(leaf)의 최소를 계산하고 기존 h와 max. 최적해는 즉시 역행하지 않으므로 unrestricted root에서 허용적이다. goal/zero h에서 조기 종료. 내부 previous 제한 결과는 다른 incoming 방향에서 안전하다고 가정하지 말고, 캐시에는 이전 이동 제한 없는 root만 저장. Timeout 도중 미완성 결과 저장 금지. 현재 pilot은 depth 0..4 전체 계산이며 캐시/솔버 통합 아님. 일관성은 가정하지 않음.

직접 C++20 GCC -O3 -Wall -Wextra -Werror, local 1.08s RSS13988KiB. depth12 42272 exact 상태: LC mean10.6837→10.893, gain3617, max8; uniform10000 LC78.6688→79.8294, gain5136, max6. parity/undo/exact bound 검증 통과. depth4 총 740239 eval calls/10000 uniform; depth0..4 동시 계산 비용, 개별 깊이 비용 아님. [소스](../../src/bounded_lookahead.hpp), [pilot](../../tests/lookahead_lc_pilot.cpp), [CSV](../../benchmarks/lookahead_lc_pilot.csv). 로컬 /mnt/data/lookahead-rd.

[신규 실제 PDB 감사](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-lookahead-pdb.yml): frozen6666 Direct+transpose+LC, exact12/Korf50/OwnUniform100/uniform10000, 각 depth0..4 별도 호출 및 시간, parity, undo, admissibility 검증. 결과 전까지 default 변경 및 캐시 통합 없음. 강도 이득 확인 시 상한 근접 상태만 selective lookup하고 exact board key로 restart 간 저장, RAM 한도 및 30초 paired 성능 검증. 기존 Gated8M 646회 run47958954518 유지.

## 재시작 유지 Bellman backup (2026-12-08)

Lookahead PDB audit run47960738178 실패: std::unordered_map include 누락. 실험 시작 전 컴파일 실패이며 실제 PDB 결과 없음. 헤더 수정, CMake 컴파일 target 추가, workflow 재실행. 별도 비용 절감 가설: 이미 확장한 상태 s의 모든 합법 이웃의 허용 하한으로 B(s)=max(h(s),1+min h(child)) 갱신. 즉시 역행 부모도 포함(검색에서만 생략), 실제 goal에는 적용하지 않는다. 중복·가지치기 이웃도 포함. 기존 immutable parent/duplicate record의 h는 상태 자체의 하한. 전체 확장이 끝난 후에만 저장. 모든 이웃의 하한이 허용적이면 최적 경로의 첫 이웃을 통해 B도 허용적. 충돌은 정확 키 일치 검사, eviction만 발생. 증분 계산 결과와 max, 재시작 간 동일 문제에서 유지, 다른 문제에 재사용하지 않음. 일관성 가정 없음, 기존 reopen 유지. Opt-in --restart-bound-window 2/4: incumbent 이후 g+h가 U에서 window 이내인 확장만 backup, 자식 cache read도 동일 근접 조건 또는 backup 중. 2^20 full-key slots, 약 24MiB 추가(실측 전). bound_backups/hits/writes CSV. 다른 실험적 옵션과 병용 제한.

직접 C++20 GCC -O3 -Wall -Wextra -Werror: 8-puzzle 전체 exact181440, MD 평균14→15.1734 (4 sweeps), 93740 상태 강화, 최대6, 183881 writes, 2842552 검사 오류0, wall0.58s RSS18432KiB. 정확 키 충돌/단조 update 검증. 이는 전체 24-puzzle solver 결과가 아니다. [CSV](../../benchmarks/restart_bound_pilot.csv). [30s paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-restart-bound-30s.yml): Gated8M baseline vs window2/4, Korf50+Stress30 240회. 실제 통합 및 해 품질 결과 대기. 로컬 pilot /mnt/data/bellman-rd.

## 실제 PDB 감사 완료 / threshold proof (2026-12-08)

Run 47965569350, artifact 16123949949 SHA-256 c6dbf18ae4e09a01e1628ad0117e6d187b8644dc9b2d7a0951f2e4bcdc1613cf verified. Intel Xeon 6975P-C Ubuntu26.04.1 GCC15.2 CPU0 pinned; full audit wall14.33s RSS939372KiB. Exact42272, Korf50, OwnUniform100, uniform10000, all known bounds/parity/undo passed. Korf50 depth0/1/2/3/4 mean81.50/81.90/82.30/82.62/82.82; depth4 improves30/50, max4. Uniform10000 depth4 improves5288, mean81.9406→83.1276, max6; 0.0207957→0.446905s full evaluation. See [CSV](../../benchmarks/lookahead_pdb_audit.csv).

목표 U-g (현재 incumbent보다 짧은 해 불가능 증명)만 판정. h≥target이면 즉시 true, 깊이 소진 또는 goal에서 부족하면 false, 그 외 모든 비역행 자식에 target-1 재귀 판정, 첫 false에서 즉시 반환. unrestricted root만 cache; false는 하한 증명 아님. 기존 전체 depth-k lookahead >=target과 동일한 논리적 판정 (귀납). 루트 h는 이미 계산된 값. 직접 5x5 LC exact42272 + uniform10000 각각 depth2/4 gap2/4 총209088개 판정 비교, 불일치/허용성/undo 오류0, GCC C++20 -O3 -Wall -Wextra -Werror, wall2.94s RSS13980KiB exit0. uniform10000 depth4 gap2 추가 평가 full730239(root 제외)→69026 (90.55% 감소); full/short 호출의 독립 시간 비교는 미실시. [CSV](../../benchmarks/threshold_lookahead_lc.csv). 로컬 /mnt/data/threshold-rd. 재현 g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/threshold_lookahead_test.cpp -o /tmp/threshold && /tmp/threshold.

신규 opt-in --threshold-lookahead 2|4, Gated8M, U-f≤2인 live 후보에서 매 8번째만 검사, 성공 시 exact-key 2^20 cache에 target 저장 후 OPEN/lower bucket에서 안전하게 제거. 캐시로 이미 증명 가능하면 sampling 없이 제거. 실패 시 기존 탐색 유지. 다른 Bellman/restart/refinement/dual/ranking 조합 금지. 목표보다 작은 비용의 경로만 찾으므로 pruning safe, 기존 global lower와 reopen 유지. 신규 counter look_attempts/evals/proved/cache_prunes. [30초 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-threshold-lookahead-30s.yml) baseline Gated8M, look2, look4, Korf50/Stress30 240회 및 shard0 실제 PDB threshold 검증(동일 full 판정/known bound, 별도 시간). 실제 통합 및 검색 성능 대기. Bellman run47965569518 진행 중, 중복 실행 없음. 추천 기본값 유지.
