# 두 점수표에 선택권 나누기와 재시도 순서 변경

2027년 1월 2일 · [이전 실험 36·37](../relay/README.md) · [경로와 단계 기록](../../benchmarks/consensus) · [평가 기준](../transfer/PROTOCOL.md)

## 1. 어떤 탐색이 뒤로 밀렸나

[이전 실험에서 나온 반례](../relay/compare.py) 6개와 37이 33을 이겼던 새 순열 2개를 개발용으로 전환했다. [진단 실행기](diagnose.cpp)로 33, 37의 재시도를 시간 제한 없이 끝까지 실행했다. 각 단계는 그때까지 찾은 최단 길이만 다음 단계에 전달한다. [367개 단계](../../benchmarks/consensus/passes.csv)의 개선 경로를 전부 재생했다.

| 문제 | 33의 개선 순서 | 37의 개선 순서 | 관찰 |
|---|---|---|---|
| 이전 순열 9 | 110 → 108 → 106 | 110 → 108 → 106 | 33은 세 번째, 37은 19번째 탐색에서 106수를 찾았다. |
| 공개 351 | 114 → 112 → 110 → 108 | 114 → 112 → 110 → 108 | 두 모델 모두 14번째 역방향 우회에서 108수를 찾았다. |
| Korf 18 | 116 → 114 → 112 → 110 | 114 → 112 → 110 | 두 모델 모두 13번째 정방향에서 110수를 찾았다. |
| Korf 48 | 115 → 109 → 107 | 109 | 37은 첫 풀이와 네 번째까지의 최단 길이가 같아 33이 성공한 역방향 탐색 자체를 생략했다. |
| 이전 순열 5 | 107 → 105 → 103 | 105 → 103 | 33의 21번째 개선을 37은 네 번째에 얻었다. |
| 이전 순열 21 | 112 → 110 | 112 → 110 | 33의 23번째 개선을 37은 세 번째에 얻었다. |

CSV의 row는 [입력 순서](consensus_cases.py)이며 pass는 1부터 센다. model, first, period, width는 호출 시점의 원래 Pass 인자다. 37의 처음과 세 번째는 trace를 쓰고 네 번째는 trace로 역방향을 유지하는 갈래와 24수마다 방향을 바꾸는 갈래를 모두 실행한다. 두 갈래를 한 단계로 기록했다. 이 무제한 실험은 5초 성적과 별개다.

## 2. 모델 38은 정체가 시작된 시점을 구분한다

37의 첫 네 탐색은 유지했다. [새 순서](schedule.hpp)는 첫 풀이, 두 번째까지의 최단 길이, 네 번째까지의 최단 길이를 구분한다. 문제 번호, 기준 길이, 이전 실행의 경로는 전달하지 않는다.

- 첫 두 탐색 사이에 개선이 있었지만 넓은 탐색 두 번으로도 더 줄지 않으면, 20수 주기로 방향을 바꾸는 폭 6,656 탐색을 앞당긴다.
- 102~109수에서는 첫 풀이부터 길이가 같아도 역방향 탐색을 실행한다. 최근 공통 조상에서 갈라진 여러 후보에 벌점을 주는 방식이다.
- 110수 이상이면 처음 8수를 역방향에서 진행하는 우회 탐색과 폭 16,384의 정방향 탐색을 먼저 배치한다. 후자는 깊이 40부터 폭을 1/8로 낮춘다.

이 규칙들은 묶어서 실험했다. 개별 규칙이 얼마나 기여했는지는 이 비교로 분리할 수 없다.

## 3. 모델 39는 점수표에 따라 다른 후보를 남긴다

[새 선택 규칙](quota.hpp)은 38의 세 번째 정방향 탐색에만 적용한다. 이미 이동한 수가 14~51이고 후보 수가 폭 8,192를 넘으면 trace로 상위 7,168개를 확정한다. 남은 모든 후보는 hard3로 다시 평가해 1,024개를 고른다. 두 점수표의 숫자 단위가 달라도 된다. 두 번째 평가는 노드에 저장된 PDB 값을 합산해 사용한다. 새 규칙은 허용적 하한과 가지치기를 바꾸지 않는다.

### 고정 폭 예비 실험

[독립 탐색](probe.cpp)은 폭 8,192, 정방향, 초기 상한 181이다. 0은 hard3, 1은 trace, 2는 hard3에 1/8, 3은 1/2을 맡긴다. 91개 입력에 네 방식을 모두 실행했다. 입력은 모두 과거 실험에서 가져온 개발 자료다.

| 집합 | hard3 | trace | 1/8 | 1/2 |
|---|---:|---:|---:|---:|
| 진단 8개 | 105.2500 | 105.2500 | 105.2500 | 105.5000 |
| 기존 실패 36개 | 110.1944 | 109.9722 | 109.9167 | 109.9167 |
| 이전 순열 47개 | 102.3617 | 102.1915 | 102.1064 | 102.2340 |

이전 순열 47개에서 1/8은 trace 대비 3승 43무 1패, 총 4수 절감이다. 평균 실행 시간은 0.4585초에서 0.5109초로 약 11% 증가했다. 1/2은 총 2수가 늘었다. 5초 실험에는 1/8만 넣었다.

## 4. 5초 비교

[실행기](../trajectory/timed.cpp)는 같은 입력을 같은 논리 CPU에서 네 번 풀고 먼저 실행할 모델을 순환한다. 워커 9개가 각각 16문제씩 처리하므로 한 워커에서 네 모델 모두 정확히 네 번 첫 순서가 된다. 문제마다 허용된 자원은 논리 CPU 하나, PDB가 준비된 뒤 탐색 5초, 내부 시한 4.9초다. Linux, AMD EPYC 9V74, GCC 14.2, Python 3.12를 사용했다. 초기 PDB 로딩은 36.38초다. 점수표와 PDB는 고정했다.

[새 순열 90개](consensus_cases.py)는 시드 2027010202로 생성했다. 이전 실험, 학습 및 공개 보드와의 중복을 검사했다. 해당 보드의 최적 길이는 모른다. 이전 실패 36개와 공개 진단 12개는 개발용이다. 앞 단락의 이전 순열 5개와 더 이른 실험의 순열 18번은 회귀 확인에만 썼다. 공개 진단은 전체 공개 546개 중 일부다.

| 집합 | 33 평균 | 37 평균 | 38 평균 | 39 평균 | 38 대 33 승·무·패 | 38 대 37 승·무·패 |
|---|---:|---:|---:|---:|---:|---:|
| 새 순열 90개 | 102.9667 | 102.9444 | 102.9444 | 102.9444 | 1·89·0 | 0·90·0 |
| 기존 실패 36개 | 109.4722 | 108.8056 | 108.8056 | 108.8056 | 12·24·0 | 0·36·0 |
| 공개 진단 12개 | 102.5833 | 102.7500 | 102.5833 | 102.5833 | 0·12·0 | 1·11·0 |
| 이전 순열 5개 | 101.4000 | 101.0000 | 100.6000 | 100.6000 | 2·3·0 | 1·4·0 |
| 이전 순열 18번 | 111 | 111 | 111 | 111 | 0·1·0 | 0·1·0 |

[시간 제한 실험](../../benchmarks/consensus/timed.csv)의 576개 경로를 모두 재생했다. 최대 4.917182초, 최대 워커 RSS 919,980 KiB였다. 38이 33보다 짧은 보드는 15개로 합계 30수를 줄였다. 이 중 14개는 개발용 보드다. 37과 비교하면 첫 네 탐색의 최단 길이가 144개 전부 같았다. 차이가 난 것은 Korf 48번의 109→107수와 이전 순열 9번의 108→106수다. 새 순열에서는 33 대비 62번 한 건만 101→99수로 줄었다. 양측 부호 검정 p = 1이므로 일반화 개선을 확인할 수 없다.

39는 새 순열 20개에서 38과 다른 경로를 찾았으나 모두 같은 길이였다. 기존 실패 40283번에서 121→119수로 개선하고 20003번에서 112→114수로 악화됐다. 예비 실험에서 기대한 순이득이 남지 않아 다음 검증 후보는 38로 정했다. 38은 재시도 순서 변경만 포함한다.

## 5. 모델 38의 공개 문제 전체 검증

모델과 점수표를 고정하고 공개 496개와 Korf 50개를 시드 2027010203으로 섞었다. 정답 길이와 문제 번호를 제외하고 4절과 같은 환경에서 한 차례 실행했다. PDB 등 초기 준비에 37.133초가 걸렸다. [546개 경로](../../benchmarks/consensus/public38.csv)를 모두 재생했고 5초 초과는 없었다. 워커 최대 RSS는 919,848 KiB다.

| 집합 | 첫 탐색에서 일치 | 네 번째까지 일치 | 최종 일치 | 평균 탐색 시간 | 최대 탐색 시간 |
|---|---:|---:|---:|---:|---:|
| 공개 496개 | 218 | 477 | 495 | 4.2243초 | 4.913643초 |
| Korf 50개 | 12 | 42 | 49 | 4.7631초 | 4.905785초 |

첫 네 번 이후에 추가로 25개가 최적 길이에 도달했다. 공개 300번은 97수에서 시작해 21번째 탐색까지도 95수를 얻지 못했다. Korf 41번은 110수에서 네 번째까지 108수로 줄였지만 20번째까지도 106수를 얻지 못했다. 마지막 탐색은 시한으로 중단될 수 있다. CSV의 case는 섞은 순서에서 0부터 센 번호로, 두 문제는 각각 228과 304다.

공개 496개 전부 일치와 Korf 49개 이상 일치를 세 회차 연속 요구하는 [기준](../transfer/PROTOCOL.md)을 충족하지 못했다. 두 집합 모두 개발에 쓰였고 새 보드 2,000개 평가도 남아 있다. 웹 기본 모델은 33으로 유지한다.

[시간 제한을 해제한 추가 진단](../../benchmarks/consensus/retry.csv)에서는 38과 39 모두 공개 300번을 22번째 역방향 탐색에서 95수로, Korf 41번을 20번째 정방향 탐색에서 106수로 풀었다. 두 탐색 모두 폭 32,768이다. 각 단계의 개선 경로를 재생했고, 이 결과는 위 5초 성적에 포함하지 않았다.

## 6. 모델 40은 넓게 탐색할 방향을 먼저 정한다

38의 첫 네 번에서 초깃값을 줄이지 못했다면 역방향을, 줄였다면 정방향을 택한다. 선택한 폭 32,768 탐색은 compact의 앞 아홉 단계 직후로 옮기고 원래 자리에서는 건너뛴다. 38과 후보 점수, 전체 탐색 목록, 시간 제한이 같다. 초반 개선이 방향 선택의 단서라는 가설은 두 실패 사례를 보고 세웠다.

전체 실행에서 38이 네 번째까지 최적 길이를 찾지 못했던 27개를 전부 뽑았다. 9개 워커가 각각 세 문제씩 같은 논리 CPU에서 38과 40의 실행 순서를 번갈아 바꿨다. [54개 경로](../../benchmarks/consensus/wide.csv)를 재생하고 두 모델의 첫 탐색과 네 번째까지의 최단 길이가 문제별로 동일한지 확인했다.

38은 25/27, 40은 27/27로 공개 300번과 Korf 41번만 2수씩 줄었다. 최대 4.909849초, 최대 워커 RSS 919,504 KiB였다. 초기 준비는 37.894초다. 이 표본은 실패 사례에 맞춰 선택했으므로 전체 검증과 분리한다.

## 7. 모델 40의 공개 문제 전체 검증

[40번 코드](https://github.com/Neogr1/24-Puzzle/commit/b597ffb970375969737c2e9936284777559ac8f2e7db1b5d51b86c11fe69be24)로 시드 2027010204를 사용해 546개를 다시 섞었다. 5절과 같은 장비에서 한 차례 실행했다. 초기 준비 37.895초를 제외하고 [546개 경로](../../benchmarks/consensus/public40.csv)를 모두 재생했다. 5초 초과는 없었고 워커 최대 RSS는 920,780 KiB였다.

| 집합 | 첫 탐색에서 일치 | 네 번째까지 일치 | 최종 일치 | 평균 탐색 시간 | 최대 탐색 시간 |
|---|---:|---:|---:|---:|---:|
| 공개 496개 | 218 | 477 | 495 | 4.2952초 | 4.918325초 |
| Korf 50개 | 12 | 42 | 50 | 4.8106초 | 4.903353초 |

38과 첫 탐색 및 네 번째까지의 최단 길이는 문제별로 전부 일치했다. 이후 27개 중 26개에서 40이 최적 길이에 도달했다. 최종 길이가 달라진 세 문제는 아래와 같다. 전체 두 회차는 실행 순서와 CPU 배정이 달라 탐색 순서 변경 효과만 따로 측정할 수 없다.

| 문제 | 기준 길이 | 38 전체 | 40 전체 | 40의 27개 실험 |
|---|---:|---:|---:|---:|
| 공개 41 | 99 | 99 | 101 | 99 |
| 공개 300 | 95 | 97 | 95 | 95 |
| Korf 41 | 106 | 108 | 106 | 106 |

공개 41에서 모델 40은 27개 실험 중 6,682,247개 상태를 확장하며 17번째 탐색까지 진행했다. 전체 검증에서는 6,165,811개 상태를 확장하고 16번째에 시한을 맞았다. 두 회차에서 더 좋은 기록만 골라 합치지 않는다. 다음 실험에서는 고정된 확장 예산을 여러 크기로 바꿔 넓은 탐색을 앞당길 때 뒤로 밀리는 탐색의 손실을 측정할 필요가 있다.

[웹 기본 모델 33](../robust/README.md)은 별도 환경에서 두 집합을 세 차례 모두 맞혔다. 40은 한 차례 545/546으로 공개 전부 일치 기준에 미달했다. 독립적인 새 순열 비교도 아직 없으므로 연구용으로 유지한다.

## 재현 방법

Python 3.12로 보관된 경로를 확인할 때 PDB가 필요 없다. 첫 명령은 두 예비 실험과 5초 비교를 모두 검산한다.

~~~sh
python3 research/consensus/verify_consensus.py
cmake -S . -B build/tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/tests --target consensus_test
ctest --test-dir build/tests -R '^consensus_test$' --output-on-failure
~~~

탐색을 다시 실행하려면 [거리표 준비](../rank/README.md)를 마치고 저장소 루트에서 아래 명령을 사용한다. 사전에 빈 결과 디렉터리를 쓴다. 마지막 두 명령은 입력 한 줄에 타일 0~23과 빈칸 24를 넣어 모델 하나만 실행하는 예다.

~~~sh
mkdir -p build/consensus/timed
g++ -O3 -std=c++20 -march=native -Isrc -fopenmp research/consensus/diagnose.cpp -lz -o build/consensus/diagnose
g++ -O3 -std=c++20 -march=native -Isrc -fopenmp research/consensus/probe.cpp -lz -o build/consensus/probe
g++ -O3 -std=c++20 -march=native -Isrc research/trajectory/timed.cpp -lz -o build/consensus/duel
for group in dev probe timed; do
    python3 research/consensus/consensus_cases.py "$group" >build/consensus/"$group".in
done
OMP_NUM_THREADS=8 OMP_PROC_BIND=true build/consensus/diagnose <build/consensus/dev.in >build/consensus/passes.csv
OMP_NUM_THREADS=8 OMP_PROC_BIND=true build/consensus/probe <build/consensus/probe.in >build/consensus/probe.csv
build/consensus/duel 9 research/trajectory/trace.txt build/consensus/timed/run --quota <build/consensus/timed.in
python3 research/consensus/verify_consensus.py build/consensus
head -1 build/consensus/dev.in | build/consensus/duel --solve --rescue
head -1 build/consensus/dev.in | build/consensus/duel --solve --quota
~~~

전체 공개 문제를 다시 실행하는 명령이다. 보관된 결과의 독립 검산은 마지막 명령만 실행하면 된다. 시한에 따라 결과가 달라질 수 있다. 추가 진단 입력은 보관된 5초 실행에서 놓친 문제로 고정했다.

~~~sh
mkdir -p build/consensus/public
python3 research/consensus/public38.py >build/consensus/public.in
build/consensus/duel 9 research/trajectory/trace.txt build/consensus/public/run --only38 <build/consensus/public.in
python3 research/consensus/public38.py build/consensus/public
python3 research/consensus/public38.py --misses >build/consensus/miss.in
OMP_NUM_THREADS=6 OMP_PROC_BIND=true build/consensus/diagnose --retry <build/consensus/miss.in >build/consensus/retry.csv
python3 research/consensus/public38.py --archive build/consensus/retry.csv
python3 research/consensus/public38.py --archive benchmarks/consensus/retry.csv
~~~

40번의 재시도 순서를 38번과 비교할 때는 38번의 전체 실행 기록에서 고른 27개를 쓴다. 단일 보드는 `--solve --wide`로 실행한다.

~~~sh
mkdir -p build/consensus/wide
python3 research/consensus/wide.py >build/consensus/wide.in
build/consensus/duel 9 research/trajectory/trace.txt build/consensus/wide/run --wide <build/consensus/wide.in
python3 research/consensus/wide.py build/consensus/wide
python3 research/consensus/wide.py --archive
~~~

40번 전체 회차는 별도의 순서로 546개를 실행한다.

~~~sh
mkdir -p build/consensus/full40
python3 research/consensus/public38.py --mode 40 >build/consensus/full40.in
build/consensus/duel 9 research/trajectory/trace.txt build/consensus/full40/run --only40 <build/consensus/full40.in
python3 research/consensus/public38.py --mode 40 build/consensus/full40
python3 research/consensus/public38.py --mode 40 --archive
~~~
