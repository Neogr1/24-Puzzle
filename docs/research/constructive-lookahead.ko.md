# 구성적 상한 및 재사용 가능한 Lookahead 하한 (2026-12-08)

## Whitmore 조사 및 독립 구현

[OEIS A087725](https://oeis.org/A087725/internal): Ben Whitmore의 2018-01-18 상한 5×5 205, 6×6 405, 7×7 716, 8×8 1164. [원본 게시물](https://forum.cubeman.org/?q=node/view/559) 및 이전 도메인 접근 실패. [Parberry의 분할 정복 연구](https://ianparberry.com/research/15puzzle/)와 관련. 이 구현은 Whitmore 원본 알고리즘의 재현이 아님. 205는 직경 상한이지 모든 상태의 하한이나 알려진 최적 길이가 아니다.

독립적인 6가지 RRCC 순서 × 고정/MD tie 2가지. 이미 완성한 셀 고정, 한/두 타일과 빈칸 위치의 reverse multi-source BFS로 각 stage 최소 이동, 마지막 3×3 181440 exact BFS. 32 stage tables, precompute0.616s. Python 로컬 uniform200 seed241208, fixed mean202.305, MD tie198.335, portfolio182.205 max231, 18/200 >205. 평균5.556ms/입력(사전계산 제외), 모든 경로 replay. wall3.44s RSS133380KiB. 기존 frozen30s artifact16116904362의 Korf50/OwnUniform100 roots 및 기존 경로 8move checkpoint 중 MD 개선 가능1519개(490/1029)에 12개 suffix 적용: root mean179.38/180.84, 기존102.54/103.72, 개선0/150; wall7.88s RSS133312KiB. 독립 replay, 알려진 lower/reference 미만 결과 없음. 고품질 solver 통합 보류, 비상용 feasible upper bound 후보만 유지. [코드](../../tools/constructive_pilot.py), [audit](../../tools/constructive_audit.py), [CSV](../../benchmarks/constructive_pilot.csv), [suffix CSV](../../benchmarks/constructive_suffix_audit.csv). 재현: python tools/constructive_pilot.py --count 200; python tools/constructive_audit.py /path/to/github-actions-artifact-16116904362.zip. 로컬 /mnt/data/constructive-rd.

## 재시작 간 재사용 후보

기존 전역 lower와 incumbent 외에 state-specific bound를 보존할 가설. 길이 k 이하의 goal 도달은 정확 경로 길이, 그 외 모든 비역행 경로에 k+h(leaf)의 최소를 계산하고 기존 h와 max. 최적해는 즉시 역행하지 않으므로 unrestricted root에서 허용적이다. goal/zero h에서 조기 종료. 내부 previous 제한 결과는 다른 incoming 방향에서 안전하다고 가정하지 말고, 캐시에는 이전 이동 제한 없는 root만 저장. Timeout 도중 미완성 결과 저장 금지. 현재 pilot은 depth 0..4 전체 계산이며 캐시/솔버 통합 아님. 일관성은 가정하지 않음.

직접 C++20 GCC -O3 -Wall -Wextra -Werror, local 1.08s RSS13988KiB. depth12 42272 exact 상태: LC mean10.6837→10.893, gain3617, max8; uniform10000 LC78.6688→79.8294, gain5136, max6. parity/undo/exact bound 검증 통과. depth4 총 740239 eval calls/10000 uniform; depth0..4 동시 계산 비용, 개별 깊이 비용 아님. [소스](../../src/bounded_lookahead.hpp), [pilot](../../tests/lookahead_lc_pilot.cpp), [CSV](../../benchmarks/lookahead_lc_pilot.csv). 로컬 /mnt/data/lookahead-rd.

[신규 실제 PDB 감사](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-lookahead-pdb.yml): frozen6666 Direct+transpose+LC, exact12/Korf50/OwnUniform100/uniform10000, 각 depth0..4 별도 호출 및 시간, parity, undo, admissibility 검증. 결과 전까지 default 변경 및 캐시 통합 없음. 강도 이득 확인 시 상한 근접 상태만 selective lookup하고 exact board key로 restart 간 저장, RAM 한도 및 30초 paired 성능 검증. 기존 Gated8M 646회 run47958954518 유지.
