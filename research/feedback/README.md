# 실패한 풀이를 읽고 탐색 정책 고치기

2027년 1월 1일 · [이전 실험 34](../trajectory/README.md) · [원시 경로](../../benchmarks/feedback) · [정식 평가 기준](../transfer/PROTOCOL.md)

Jiayi Weng의 [Learning Beyond Gradients](https://github.com/Trinkle23897/learning-beyond-gradients/blob/main/learning-beyond-gradient.en.md)와 [Beating Neural Nets with Code](https://github.com/Trinkle23897/beating-neural-nets/blob/main/beating-neural-nets.en.md)에서 제안한 Heuristic Learning을 한 차례 적용했다. 코딩 에이전트가 기존 경로를 읽고 탐색 규칙을 수정한 뒤 새 입력에서 재검증했다. 이 문서와 반례 테스트를 다음 수정의 근거로 보관한다. 실행 중에는 LLM을 호출하지 않는다. 이미 학습한 hard3와 trace의 값은 고정했다. 이 실험으로 강화학습과의 성능 차이를 측정할 수는 없다.

## 관찰과 반례

[개발용 36개](../../benchmarks/trajectory/residual.csv)에서 두 문제가 눈에 띄었다. 폭 8,192, 초기 상한 181로 실행한 독립 탐색의 이동 수다. 교대 탐색은 목표 쪽에서 시작해 24수마다 탐색 방향을 바꾼다.

| 문제 | trace 정방향 | trace 교대 | hard3 교대 |
|---|---:|---:|---:|
| 10123 | 110 | 108 | 106 |
| 20097 | 113 | 111 | 109 |
| 40272 | 116 | 116 | 114 |
| 20227 | 103 | 101 | 103 |

[두 정책](policy.py)에 전달되는 정보는 요청한 탐색이 돌려준 경로뿐이다. 문제 번호와 기준 길이는 평가에만 쓴다.

- retry는 trace 교대가 trace 정방향보다 짧을 때만 hard3 교대를 추가하고 최단 결과를 보존한다. 10123과 20097에서는 성공하지만 40272에서는 재시도하지 않는다.
- split은 trace 정방향과 hard3 교대를 한 번씩 실행한다. 40272까지 살리지만 20227에서는 2수를 잃는다.

### 균일 순열 80개로 두 규칙 검증

시드 2027011201로 새 보드를 만들고 두 점수표와 두 방향의 조합 320개를 모두 실행했다. 독립 실행이므로 [기록 재생](evaluate.py)에서 정책이 요청한 호출만 집계할 수 있다. 집계한 노드 수는 실제 확장 수다. 풀이 길이는 짧을수록 좋고 승·무·패는 trace 두 방향 대비다.

| 정책 | 실행 횟수 | 확장 노드 | 평균 이동 수 | 승·무·패 |
|---|---:|---:|---:|---:|
| trace 두 방향 | 160 | 120,719,931 | 102.2375 | 0·80·0 |
| hard3 두 방향 | 160 | 120,803,408 | 102.2375 | 6·68·6 |
| retry | 170 | 128,764,327 | 102.2375 | 0·80·0 |
| split | 160 | 120,756,456 | 102.1875 | 3·76·1 |

retry는 개발용에서 9회 추가로 4수를 줄였지만 새 보드에서 10회 추가로 0수를 줄였다. 모든 보드에서 재시도하면 합계 6수를 줄이므로 무작위 10개를 비복원 추출해 재시도할 때 기대 절감량은 6 × 10 / 80 = 0.75수다. 같은 호출 횟수로 계산한 기댓값이다. 실제로 개선 가능한 10, 49, 50번은 모두 첫 두 길이가 같았다. 재시도 조건을 폐기했다.

split은 이 세 문제를 줄이고 60번에서 106→108수로 악화됐다. 양측 부호 검정 p = 0.625로 근거가 약하다. [회귀 테스트](test_policy.py)는 개발용 성공 두 건과 새 보드의 반례를 보존한다. 80개는 이후 개발용으로만 취급한다.

## 5초 솔버에서의 확인

[실험 모델 35](../robust/early.hpp)는 33의 초반 네 번을 아래와 같이 바꿨다. 정방향과 역방향에 쓸 점수표를 나누고 마지막 탐색을 교대로 변경했다. 두 변경의 개별 효과는 이 비교에서 분리되지 않는다.

| 폭과 시작 방향 | 기본 33 | 실험 34 | 실험 35 |
|---|---|---|---|
| 512 정방향 | hard3 | trace | trace |
| 2,048 역방향 | hard3 | trace | hard3 |
| 8,192 정방향 | hard3 | trace | trace |
| 8,192 역방향 | hard3 | trace | hard3, 24수마다 교대 |

5초 솔버는 앞에서 얻은 최단 길이를 다음 탐색의 상한으로 쓰고 초반 성과에 따라 후속 탐색을 배정한다. 독립 탐색과 결과가 달라질 수 있다. 같은 보드의 세 모델을 같은 논리 CPU에서 순환 순서로 실행했다. Linux, GCC 14.2, PDB 로딩 후 8개 워커, 한 풀이당 1 CPU, 내부 종료 시점 4.9초다. 새 균일 순열은 시드 2027011202를 사용했다. 기존 실패와 공개 진단은 34를 평가한 같은 문제들이다.

| 집합 | 33 평균 | 34 평균 | 35 평균 | 35 대 33 승·무·패 | 35 대 34 승·무·패 |
|---|---:|---:|---:|---:|---:|
| 새 순열 48개 | 101.7292 | 101.7292 | 101.7708 | 0·47·1 | 0·47·1 |
| 기존 실패 36개 | 109.7500 | 109.2500 | 109.1944 | 10·26·0 | 5·27·4 |
| 공개 진단 12개 | 102.7500 | 102.9167 | 102.9167 | 0·11·1 | 0·12·0 |

[실행 결과 288개](../../benchmarks/feedback/timed.csv) 모두 경로 재생을 통과했다. PDB 준비 58.67초를 제외한 최장 실행은 4.924초, 최대 워커 RSS는 914,468 KiB다. 기존 실패 집합은 정책 설계에 사용했다. 보관된 짧은 경로 길이 이하로 도달한 문제는 33이 2개, 34가 11개, 35가 12개였다. 공개 진단 1048번에서 33은 107수, 34와 35는 109수를 기록했다. 이 표본으로 일반화 개선이 확인되지 않아 웹 기본값은 33을 유지한다.

새 순열에서는 35가 33보다 초반 네 패스까지 3승 44무 1패였지만, 3·11·29번의 이득은 후속 탐색에서 33이 따라잡았다. 18번의 손해만 남았다. 세 모델 모두 첫 풀이가 113수였고, 33과 34는 네 번째 탐색 이내에 111수를 찾았다. 35는 14번을 탐색해도 113수였다. [검증기](feedback_timed.py)는 각 모델의 첫 길이, 초반 길이, 최종 길이, 실행 횟수를 함께 출력한다.

다음 수정은 18번을 포함한 회귀 사례에서 네 패스 각각의 결과를 기록하고, 35의 점수표 배정은 유지한 채 마지막 탐색만 역방향으로 되돌려 원인을 분리한다. 이때 18번의 목표는 이미 찾은 111수 이하다. 번호로 탐색을 분기하지 않는다. 이 실험의 새 순열도 규칙 수정에 사용한 뒤에는 별도 시드로 다시 평가한다.

## 재현

저장소 루트에서 아래 명령으로 보관한 경로를 재생하고 시간, 길이, 회귀 사례를 확인한다. Python 3.12 기준으로 PDB가 필요 없다.

~~~sh
python3 research/feedback/test_policy.py
python3 research/feedback/evaluate.py --archive
python3 research/feedback/feedback_timed.py --archive
~~~

탐색을 재실행하려면 [PDB 준비](../rank/README.md) 후 다음 명령을 사용한다. 시간 제한에 따른 실행별 편차가 있다. 마지막 명령에서 보드마다 빈칸을 24로 두고 한 줄에 25개 정수를 입력하면 35만 실행한다.

~~~sh
mkdir -p build/hl/timed
g++ -O3 -march=native -std=c++20 -Isrc -fopenmp research/trajectory/compare.cpp -lz -o build/hl/compare
python3 research/feedback/evaluate.py >build/hl/boards.in
OMP_NUM_THREADS=8 OMP_PROC_BIND=true build/hl/compare research/trajectory <build/hl/boards.in >build/hl/trials.csv
python3 research/feedback/evaluate.py build/hl/trials.csv
g++ -O3 -march=native -std=c++20 -Isrc research/trajectory/timed.cpp -lz -o build/hl/duel
python3 research/feedback/feedback_timed.py >build/hl/timed.in
build/hl/duel 8 research/trajectory/trace.txt build/hl/timed/run --split <build/hl/timed.in
python3 research/feedback/feedback_timed.py build/hl/timed
build/hl/duel --solve --split
~~~
