# Cut-budget integer closure 연구 (2026-12-07)

[English](cut-budget.en.md) | [목차](../README.md)

## 가설과 안전성

5×5에는 8개 경계가 있고 각각의 실제 이동은 정확히 하나의 경계를 통과한다. 경계 i에 대한 각 실제 타일의 시작/목표 양쪽 위치 차이를 합친 값 m_i는 필수 횡단 횟수이며, 실제 총 횡단 횟수 c_i=m_i+2x_i, x_i는 음이 아닌 정수다. 경계 부분집합 S에 속하는 이동만 비용 1로 세고 나머지 비용 0인 명시 빈칸 추상 PDB를 구축한다. 각 비중첩 타일 분할에서 더한 거리의 최대값 L_S는 실제 c(S) 이하이다. 따라서 x(S)≥(L_S−m(S))/2. row/column linear conflict의 최소 LIS 제거 수도 수직/수평 제약에 추가 가능하다. 모든 실제 해의 x가 feasible이므로 MD+2 min sum(x)는 허용적이다. disjoint mask cover는 정수 최적화의 저비용 완화. gated dual은 실제 역경로의 공간 경계 비용을 보존하고 목표 빈칸을 연결요소 내부에서 0비용으로 연결할 수 있을 때만 조회, 그 외 타일별 필수 횡단 수 사용. 각 경계에 대해 정규/dual 하한을 max로 합친다. Dual 일관성은 보장되지 않는다.

관련 선행연구: [Additive Pattern Database Heuristics](https://arxiv.org/abs/1107.0050), [Early Work on Optimization-based Heuristics for the Sliding Tile Puzzle](https://tzin.bgu.ac.il/~felner/2015/VCT.pdf), [Dual Lookups in Pattern Databases](https://ijcai.org/proceedings/2005/12). 일반 비용 분할/정수 커버/Dual 자체는 신규가 아님. 여기서는 공간 경계별 왕복 예산의 부분집합 제약 결합을 독립적으로 연구; 세계 최초 주장 불가.

## 독립 실험

[소스](../../tests/cut_budget_pilot.cpp), [CSV](../../benchmarks/cut_budget_pilot.csv). 3×3, 4개 4타일 그룹(4+4 분할 두 개), 15개 nonempty cut mask, 60개 독립 0-1 BFS 테이블. 전체 도달 concrete BFS 181440 상태, 483840 directed edge. 기준 regular full-cost additive max + line conflict. Axis 715개 개선, disjoint 1230, integer 4145, scalar dual 5812, dual integer 11996. Dual integer는 scalar dual보다 6188개 추가 개선(합계 +12378). 허용성 위반 전부 0, regular/axis/disjoint/integer 일관성 위반 0, scalar dual 3966, dual integer 3888. 평균 하한 19.7842→19.9196, 최대 +6. 8-puzzle의 하한 강화이지 24-puzzle 해 품질/속도 개선 실측은 아님.

직접 실행 /mnt/data/cut-rd/cut_budget.cpp, results.csv, test.log; GCC 14.2.0, AMD EPYC 9V74, Linux 6.18.64 x86_64, C++20 -O3 -Wall -Wextra -Werror, 단일 프로세스 affinity 미고정. 벽시계 0.40s, RSS 26024KiB, 종료 0, 테이블 생성 0.0564s 및 전체 상태 하한 평가 0.2510s. 재현: g++ -std=c++20 -O3 -Wall -Wextra -Werror tests/cut_budget_pilot.cpp -o /tmp/cut_budget && /usr/bin/time -v /tmp/cut_budget. CTest 등록. 통합 CI 대기.

다음: 실제 5×5 3타일 PDB로 8 경계 중 singleton/axis/selected pairs/full mask의 subset 선택과 강도·비용 측정. 255개 mask 전체를 6666 규모로 생성하지 말 것. 8변수 integer closure 대신 안전한 disjoint/cover lower bound 또는 작고 제한된 정확 풀이 사용. 동일 PDB 예산 및 실제 paired search에서 이득 확인 전 기본 추천 변경 금지.

## 5×5 세 타일 확장: 음성 결과 (2026-12-07)

[소스](../../tests/cut_budget_5x5_pilot.cpp), [CSV](../../benchmarks/cut_budget_5x5_pilot.csv). 기존 6666을 8개 3타일 그룹으로 분할, 8 singleton + 6 adjacent same-axis pair + 16 cross-axis pair + 2 axes + full=33 masks. 그래프 공유, explicit blank 0-1 BFS 264개 (각 303600 유효 상태), dense bytes 103125000. 기준은 같은 3타일 full-cost additive 및 LC max, 6666 기준이 아님. 300개 parity-corrected uniform 학습 입력에서 greedy disjoint marginal mask 선택(추가 선택 0), 분리된 후속 1000개 무작위(최적 미상), depth12 BFS 42272개, Korf50 50개 검사. Axis/disjoint/integer/selected 모두 기준보다 강화된 상태 0; 정확 참조 위반 0, bounded integer cutoff 0. 평균 하한 10.8057/79.335/78.74. Dual 또는 4~6타일 구성은 이번에 검증하지 않음. 3타일 구성 실용화 보류, 더 큰 또는 교차 그룹의 실제 추가 정보 이득 검토 후 진행.

로컬 /mnt/data/cut5-rd/pilot.cpp, results.csv, test.log, exit 0, GCC 14.2.0 C++20 -O3 -Wall -Wextra -Werror, AMD EPYC 9V74 Linux 6.18.64, 단일 CPU 프로세스(affinity 미고정), wall 1.44s, peak RSS 126196KiB, 생성 1.31034s. 재현: g++ -std=c++20 -O3 -Wall -Wextra -Werror tests/cut_budget_5x5_pilot.cpp -o /tmp/cut5; awk '!/^#/ && NF { $1=""; print }' benchmarks/korf50.txt > /tmp/korf5.txt; /usr/bin/time -v /tmp/cut5 /tmp/korf5.txt. 선택적 파일 인자는 distance + 25 tiles 형식. CTest에는 추가하지 않음(독립 연구 실행). 로컬 clone DNS 실패, connector로 커밋.
