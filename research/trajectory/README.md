# 경로를 따라 거리가 줄어드는 정도까지 학습하기

2027년 1월 1일 · [이전 빈칸 실험](../survival/access.ko.md) · [평가 기준](../transfer/PROTOCOL.md) · [실행별 경로](../../benchmarks/trajectory)

## 최근 연구에서 가져온 아이디어

| 연구 | 이 솔버에 적용한 부분 |
|---|---|
| [Seddiqi 외, ICML 2026](https://proceedings.mlr.press/v306/seddiqi26a.html) | 경로 안의 깊이 변화와 인접 상태 순위 평가를 분리했다. 원 논문은 루빅스 큐브에서 HMM으로 불확실한 깊이를 추정한다. 여기서는 실제로 찾은 풀이의 구간 길이를 약한 학습 신호로 사용한다. |
| [Aichmüller 외, ICML 2026](https://proceedings.mlr.press/v306/aichmuller26a.html) | 탐색이 생성한 데이터를 학습에 되먹이는 발상을 사용했다. 현재 인접 타일 평가식이 선호하는 우회 경로로 학습 자료를 한 차례 갱신했다. 이 저장소의 [기존 학습](../diversity/METHODS.md)에도 유사한 방식이 있었다. |
| [Mitigating Min-Backup Bias, 2026년 12월 프리프린트](https://arxiv.org/abs/2612.20651) | 역이동이 가능한 그래프의 거리 제약을 학습에 넣었다. 논문은 15·35퍼즐에서 Bellman 갱신을 바꿨다. 이 솔버는 Bellman 학습을 하지 않으므로 두 끝의 거리 차이에 벌점을 주는 방식으로 응용했다. 원 논문의 DoBell·MAME 성능은 이 실험과 직접 비교할 수 없다. |
| [Optimize Planning Heuristics to Rank, NeurIPS 2023](https://proceedings.nips.cc/paper_files/paper/2023/hash/50ea4dbd1cff6bd3daef939eff10c092-Abstract-Conference.html) | 기존의 쌍별 순위 손실을 대조군으로 유지했다. |

## 무엇을 학습했나

[기존 풀이 300개](../rank/training.txt)에서 보드당 800개 구간을 만든다. 앞의 270개 보드에서 216,000개를 학습하고 뒤의 30개에서 24,000개를 평가했다. 공개 496개와 Korf 50개의 정답은 학습에 쓰지 않았다.

한 구간에서 목표를 임의로 정한 뒤 출발점 R과 k수 진행한 두 상태를 [기록한다](sample.cpp). P는 보관된 경로를 따라간 상태다. A는 첫 수를 바꾸고 기존 평가식으로 폭 1~8의 빔 탐색을 한 상태다. P와 A가 같으면 다시 뽑는다. 절반은 바로 옆 후보 비교(k=1)이며 나머지는 4~18수다. 보관 경로가 최적이라는 보장은 없다.

[학습](train.py)은 점수 h가 작을수록 좋은 후보라고 본다. 모든 모델에 같은 초기값과 L2 규제를 사용한다. 기존 인접 타일 점수를 학습 구간에서 이동 수 단위에 맞춘 뒤 이 값에서 크게 벗어나는 것을 규제한다.

- 순위 손실은 h(A) − h(P)가 커지도록 유도한다.
- 경로 손실은 h(R) − h(P)가 k에 가까워지도록 한다. 실제 최단 경로라면 이 차이가 정확히 k다.
- 역이동 제약은 |h(A) − h(R)|가 k를 초과하는 부분에만 벌점을 준다. 양방향으로 k수 만에 갈 수 있는 두 상태의 실제 남은 거리 차이는 k를 넘을 수 없다.

마지막 두 항의 제곱합을 2k로 나누고 계수 0, 0.6, 3을 적용한 세 모델을 pair, trace, strong으로 표기했다. 세 모델 모두 L-BFGS 반복 한도 100회에 도달했다. 수렴을 보장하지 않는다. 회전과 반사를 공유하는 4,839개 계수를 4,096배 정수화한 뒤 기존 FastEdge 형식으로 펼쳤다. 탐색 시 추가 신경망 계산이 없다. 이 점수는 순위에만 쓰고 기존 PDB 하한으로 가지치기한다. 검증용 24,000개 구간에서 세 모델 각각 두 종류의 정수 점수 차이가 Python과 C++에서 모두 일치했다.

## 검증 결과

base는 기존 어려운 우회 학습과 일반 학습의 1대 1 혼합, hard3는 Early 33의 첫 네 패스에서 쓰는 3대 1 혼합이다. 경로 감소량 평균 절대 오차는 학습 구간에서 모델마다 하나의 배율을 보정한 뒤 계산했다. 분류 동률은 0.5로 센다.

| 점수 | 한 수 판별률 | 4~18수 판별률 | 감소량 평균 절대 오차 | 예비 120개 평균 이동 수 |
|---|---:|---:|---:|---:|
| base | 90.24% | 85.16% | 1.220 | 103.7083 |
| hard3 | 90.13% | 85.37% | 1.223 | 103.7750 |
| pair | 90.73% | 86.13% | 1.091 | 103.6417 |
| trace | 91.11% | 86.83% | 0.956 | 103.6083 |
| strong | 91.22% | 87.43% | 0.874 | 103.6583 |

판별률이 가장 높았던 strong의 실제 경로는 trace보다 평균 0.05수 길었다. 시드 2027011101의 균일 순열 120개에서 평균 풀이가 가장 짧았던 trace를 고정했다. 이후 새 균일 순열 160개(시드 2027011102)에 같은 폭 2,048의 정방향 한 번을 적용했다.

| 점수 | 평균 이동 수 | 평균 초 | trace의 승·무·패 | 동률 제외 양측 부호 검정 p |
|---|---:|---:|---:|---:|
| base | 102.8500 | 0.243 | 20·124·16 | 0.618 |
| hard3 | 102.9375 | 0.248 | 27·116·17 | 0.174 |
| pair | 102.8250 | 0.250 | 18·130·12 | 0.362 |
| trace | 102.7750 | 0.247 | 비교 기준 | 해당 없음 |

hard3 대비 160개에서 합계 26수를 줄였다. 같은 데이터로 순위만 재학습한 pair와의 차이는 합계 8수다. 각각의 효과를 확정할 증거는 부족하다. 시간에는 PDB 로딩을 포함하지 않는다.

### 기존 잔여 36개

상한 181에서 폭 8,192로 정방향과 역방향부터 24수마다 교대하는 두 탐색을 각각 실행했다. 짧은 쪽을 채택했을 때 이전 실패 길이보다 짧은 경로는 base 5개, hard3 7개, pair 7개, trace 10개였다. 같은 순서로 평균 109.639, 109.528, 109.583, 109.417수다. 이전 실험까지 남은 5개 중 20227은 교대 탐색으로 103→101수, 40323은 정방향으로 114→112수를 얻었다. 어떤 실행에도 정답이나 이전 길이를 입력하지 않았다.

5개 보드에 대해 기존 방향 일정 10개씩을 세 학습 모델에 적용해 150회 더 실행했다. pair는 복구하지 못했고 trace와 strong은 각각 같은 두 문제를 복구했다. 앞선 실험과 합쳐 한 번이라도 이전 실패 길이보다 짧은 경로를 찾은 보드는 31개에서 33개로 늘었다. 20064, 40272, 40297은 남았다. 각기 다른 실행을 합친 진단 수치이며 5초 실행의 성적과 구분한다.

## 5초 실험 모델 34

[실행기](timed.cpp)는 [기존 탐색](../robust/early.hpp)의 첫 네 패스에서만 hard3 대신 trace를 사용한다. 이후 점수, 방향, 폭, 내부 종료 시점 4.9초는 기존 정책을 유지했다. 초반 결과가 후속 경로 선택에 영향을 주므로 실제로 실행하는 패스가 달라질 수 있다. 33과 34를 같은 논리 CPU에 배정하고 먼저 실행할 모델을 번갈아 바꿨다. 입력에는 보드 25칸만 들어 있다.

| 평가 집합 | 33 평균 | 34 평균 | 34 승·무·패 | 34가 줄인 총 이동 수 | 양측 부호 검정 p |
|---|---:|---:|---:|---:|---:|
| 새 균일 순열 80개 | 102.0875 | 102.0125 | 4·75·1 | 6 | 0.375 |
| 과거 잔여 36개 | 109.9167 | 109.3611 | 9·27·0 | 20 | 0.00391 |
| 공개 진단 12개 | 103.0833 | 103.2500 | 0·11·1 | −2 | 1.000 |

- 새 순열은 시드 2027011103을 썼다. 첫 네 패스까지 6승 72무 2패였고 마지막에는 5개 보드만 차이가 났다. 평균 시간은 4.9006초와 4.9012초였다. 이 80개에서는 최적 길이를 모른다.
- 잔여 집합은 과거의 실패를 기준으로 선택했고 실험 설계에도 사용했다. 34가 보관된 짧은 경로 길이 이하로 도달한 문제는 9개였다. 이 표본에서의 차이를 일반화 성능으로 해석할 수 없다.
- 공개 진단은 기존 난점 위주로 고른 공개 4개와 Korf 8개다. 최적 일치는 9/12에서 8/12로 줄었다. Korf 18번은 110수에서 112수가 됐다. 두 모델 모두 초반 112수였고 33은 14개 패스, 34는 13개 패스를 실행했다. 단일 회차이므로 부하와 탐색 순서의 영향을 분리하기 어렵다.
- PDB 준비 87.02초를 제외했다. 256개 경로를 모두 재생했고 5초 초과 0개, 최장 4.9185초 이내였다. 워커 최대 RSS는 881 MiB 이내였다. 같은 워커가 두 모델을 번갈아 실행해 메모리 최고치는 공유된다.

**채택 판단**. 34를 별도 실험 모델로 제공한다. 웹 기본 모델은 33이다. 34에서 공개 546개 반복 검증과 신규 2,000개 정식 평가는 진행하지 않았다. 다음 실험에서는 첫 네 패스를 모두 교체하는 조건과 두 번째 방향에만 새 점수를 쓰는 조건을 같은 노드 예산으로 비교한 뒤 5초 조건에서 다시 검증한다.

### 모델 34만 실행하기

저장소 루트에서 기존 33번과 같은 PDB를 사용한다. 각 줄은 빈칸을 24로 표시한 25개 정수다. 여러 줄을 한꺼번에 주면 거리표를 한 번 읽는다. 첫 줄부터 0으로 번호를 매기며 경로는 빈칸 방향이다. length와 lower가 같으면 최적 길이가 확인된다.

~~~sh
mkdir -p build/traj
g++ -O3 -march=native -std=c++20 -Isrc research/trajectory/timed.cpp -lz -o build/traj/model34
echo '0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23' | build/traj/model34 --solve
~~~

## 재현

Linux, Xeon Platinum 8573C, GCC 14.2, Python 3.12.16, NumPy 2.3.5, SciPy 1.17.0. 한 문제의 한 탐색은 한 논리 CPU에서 실행했다. 동시에 여러 문제를 실행했고 실험 중 다른 빌드와 별도 PDB 로딩도 있었다. CPU 부하와 탐색 시간 제한에 따라 경로가 달라질 수 있다. 실행별 CSV의 row와 case는 입력 순서에 따른 0부터 시작하는 번호다. 예약된 원래 문제 번호는 평가용 Python에서만 복원한다.

[기존 생성 방법](../rank/README.md)에 따라 db 아래 6666 네 그룹과 여섯 보충표를 준비한다. 학습을 생략하려면 보관된 세 txt를 직접 사용할 수 있다. 경로 재생과 집계만 실행할 때는 PDB가 필요 없다.

~~~sh
mkdir -p build/traj/timed
export OPENBLAS_NUM_THREADS=1
g++ -O3 -march=native -std=c++20 -Isrc -fopenmp research/trajectory/sample.cpp -lz -o build/traj/sample
OMP_NUM_THREADS=8 build/traj/sample <research/rank/training.txt >build/traj/train.bin
OMP_NUM_THREADS=1 python3 research/trajectory/train.py build/traj/train.bin build/traj
g++ -O3 -std=c++20 -Isrc research/trajectory/check.cpp -o build/traj/check
python3 research/trajectory/check.py build/traj/train.bin build/traj/check research/trajectory
g++ -O3 -march=native -std=c++20 -Isrc -fopenmp research/trajectory/compare.cpp -lz -o build/traj/compare
for group in screen confirm residual sweep; do
    python3 research/trajectory/bench.py "$group" >build/traj/batch.in
    OMP_NUM_THREADS=8 OMP_PROC_BIND=true build/traj/compare research/trajectory <build/traj/batch.in >build/traj/"$group".csv
    python3 research/trajectory/bench.py "$group" build/traj/"$group".csv
done
g++ -O3 -march=native -std=c++20 -Isrc research/trajectory/timed.cpp -lz -o build/traj/duel
python3 research/trajectory/timed.py >build/traj/duel.in
build/traj/duel 8 research/trajectory/trace.txt build/traj/timed/run <build/traj/duel.in
python3 research/trajectory/timed.py build/traj/timed
~~~

보관본 검산은 다음과 같다.

~~~sh
for group in screen confirm residual sweep; do
    python3 research/trajectory/bench.py "$group" --archive
done
python3 research/trajectory/timed.py --archive
~~~
