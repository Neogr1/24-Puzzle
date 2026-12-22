# 후보 경로의 점수를 개선한 두 실험

[이전 세대와 측정 기록](../full/README.md) · [원자료](../../benchmarks/relative_diversity) · [실험 결과](README.md)

## 두 실험의 공통 조건

같은 입력 안에서 논리 CPU를 하나 정해 모델을 차례로 실행한다. 각 모델은 처음부터 직접 경로를 찾는다. 30초는 실행 순서를 번갈아 바꾸고, 5초의 네 가지 방식은 네 문제마다 각각 한 번씩 각 순서에 배치한다. 워커 네 개가 서로 다른 문제를 동시에 풀 수 있고 CPU별로 담당한 순서는 고정될 수 있다. 러너 간의 기종 및 부하 차이와 반복 실행 변동은 남는다. 각 CSV의 rss_kib는 공유 메모리를 포함한 워커의 누적 최고치다.

상대 순열은 현재 보드의 각 타일을 목표에서의 칸 번호로 바꾼다. 역순열을 취하면 시작과 목표가 바뀌므로 두 끝에서 번갈아 이동할 수 있다. PDB로 계산하는 하한은 상한에 도달한 후보를 버릴 때 쓴다. 학습 점수는 같은 깊이에서 유지할 상태의 순서를 정한다. 빔에서 탈락한 상태를 근거로 최적성을 주장하지 않는다. known 필드는 평가에만 쓰며 탐색 중에는 이미 직접 구한 해 길이와 허용적인 하한을 사용한다.

### 문제와 성적의 해석

- 공개 496개는 최적 거리가 알려져 있다. 성능 평가 및 실패 분석에 반복 사용했다. Korf 50개도 기준 길이가 있으며 14개는 이전의 70개 예비 시험에 포함됐다. 5초와 30초 실험은 독립적으로 시작한다.
- 최적 길이와 일치한 수와 탐색이 보고한 하한까지 길이가 같았던 수를 분리한다. 알려진 최적 길이를 초과한 이동 수를 평균할 때는 전체 문제 수로 나눈다. 같은 보드의 후보가 대조군보다 짧으면 승, 같으면 무, 길면 패다.
- 균일 순열 94개와 추가 160개는 최적 길이를 모른다. 시작점에서 타일 24는 빈칸이다. 타일의 역전 개수가 홀수면 0과 1의 위치를 교환한다. 풀 수 있는 배열과 풀 수 없는 배열을 이 치환으로 일대일 대응시킬 수 있다. 학습 및 기존 56개, 공개 496개, Korf, 새 집합 사이에 같은 시작 보드가 없음을 확인한다. 새 94개는 두 실험에 모두 들어 있다. 별도 160개는 인접 타일 실험에만 들어 있다. [생성 코드](../neighbors/boards.py).
- 처음 94개와 추가 160개는 두 방식의 결과를 보기 전에 점수와 패스 순서를 정했다. 각 문제를 여러 모델로 풀어 보고 최솟값만 취하는 집계는 하지 않았다. 원래 해와 다른 경로의 우열을 예측하는 정확도는 실제 퍼즐의 최적 거리 일치율과 다른 값이다.
- 대응 부호검정은 동률을 제외한 양측 검정이고, 최적 길이 일치 전환은 정확 McNemar 검정을 사용한다. 신뢰구간은 보드별 차이를 복원추출해 20,000회 평균을 계산한 뒤 양끝 2.5%를 제외했다. 이 구간은 컴퓨터의 재실행 편차나 모형 선택 효과를 포함하지 않는다. 보조 비교가 여러 개 있고 다중검정 보정은 하지 않았다.

## 1. 실제 탐색이 헷갈리는 경로로 추가 학습

[기존 무작위 경로 300개](../rank/training.txt)를 그대로 사용했다. 처음 270개에서 324,000쌍을 학습하고 끝의 30개에서 36,000쌍을 따로 평가했다. 첫 수를 원래 해와 다르게 둔 뒤 직전 이동의 취소를 금지하고 3~16수 동안 기존 모델로 폭 1~6의 빔 탐색을 수행했다. 그 뒤 남아 있는 후보 중 하나를 무작위로 고른다. 비교할 원래 해의 구간은 같은 이동 수를 가지며 목표까지 적어도 10수가 남는다. 원래 경로가 항상 최적일 필요는 없고 다른 경로도 동등하거나 더 짧을 수 있다. 이 오차를 포함한 표본으로 두 비용 차이에 로지스틱 손실을 적용했다.

학습에 쓰는 자료를 실제 탐색 중 방문할 상태에 가깝게 만드는 방향은 [Negrinho, Gormley, Gordon의 빔 탐색 학습 연구](https://proceedings.neurips.cc/paper_files/paper/2018/hash/967c2ae04b169f07e7fa8fdfd110551e-Abstract.html)와 관련된다. 여기서는 한 번 고정한 이전 모델이 생성한 후보와 원래 경로를 비교했다.

| 학습 자료와 점수 | 기존 우회 경로 판별 | 어려운 우회 경로 판별 |
|---|---:|---:|
| 기존 점수 | 96.58% | 81.49% |
| 어려운 우회로만 재학습 | 95.53% | 86.97% |
| 기존과 재학습을 같은 비율로 합산 | 96.57% | 84.57% |
| 인접 목적지 추가, 어려운 우회로 학습 | 96.02% | 90.68% |
| 인접 목적지 추가, 두 학습을 3대 1로 합산 | 96.75% | 89.94% |

각 열은 같은 보드 30개의 서로 다른 경로쌍이다. 동률은 0.5회로 계산한다. delta.txt는 추가 학습으로 얻은 전체 계수다.

### 실패 사례를 활용한 탐색 순서 선택

기존 모델이 별도 CPU 측정에서 놓친 21개를 골랐다. 첫 시험은 폭 8,192에서 39가지 설정으로 819회 수행했고, 추가 시험은 폭 16,384 또는 32,768에서 24가지를 504회 수행했다. 각 입력의 상한에는 기존 모델이 찾은 실제 해 길이를 썼다. 탐색 시간을 제한하지 않았다. 기존 두 환경에서 함께 놓친 10개 중 첫 시험 어느 한 곳에서라도 줄어든 것이 2개, 추가 시험에서는 7개였다. 추가 시험에서 일곱 문제는 역방향으로 재학습 점수를 쓰거나, 같은 비율로 합산한 점수에서 16수 또는 32수마다 방향을 바꾸는 세 번의 탐색으로도 줄었다. 이는 탐색 순서를 선택한 근거다. 정식 성적에는 모든 입력에서 독립적으로 다시 실행한 결과만 쓴다.

[640문제 실험](https://github.com/Neogr1/24-Puzzle/actions/runs/50978791131)에서 5초 대조군 9와 14, 15는 점수만 바꿨다. 16은 처음 네 패스는 대조군과 같고 다음부터 재학습과 혼합 점수, 주기적인 방향 전환을 사용한다. 30초 대조군 11은 처음 최대 13초 동안 학습 양방향 탐색을 하고 남은 시간에 정방향 탐색을 한다. 12는 그 사이에 세 번의 탐색을 우선한 추가 패스에 최대 7.25초를 배분한다. 두 버전 모두 29.75초까지를 내부 계산 예산으로 잡았다. 12의 relative는 추가 패스 직전 길이이고 rev는 그 직후 길이다. 11의 relative는 처음 네 패스 이후이고 rev는 최대 13초 단계 직후다.

## 2. 서로 이웃한 두 타일의 목적지를 함께 평가

기존 모형은 각 타일이 목표의 어느 방향에 있는지 2×2 창에서 본다. 같은 방향에 놓여 있어도 목적지의 순서나 간격이 다를 수 있다. 가로 20쌍과 세로 20쌍 각각에서 두 타일의 실제 목적지 칸을 함께 입력했다. 빈칸은 별도 값 25를 쓴다. 이 표를 상대 순열과 역순열에서 각각 읽어 더한다. 회전과 반사를 적용할 때 두 칸의 순서가 바뀌면 두 목적지도 같이 바꾼다. 모든 방향을 직접 펼치면 40 × 26 × 26개이고 대칭을 묶으면 3,416개 계수를 추가한다. 전체 계수는 1,423개에서 4,839개로 늘었다. L-BFGS의 반복 상한 120회에서 훈련을 끝냈다.

| 폭 2,048 고정, 70개 보드의 양방향 총 140회 | 최적 길이 일치 | 초과 이동 합계 | 합계 시간 |
|---|---:|---:|---:|
| 기존 점수 | 53 | 262 | 25.25초 |
| 어려운 경로 학습 | 50 | 250 | 25.28초 |
| 두 점수 합산 | 62 | 210 | 25.19초 |
| 인접 목적지 추가, 어려운 경로 학습 | 76 | 164 | 42.42초 |

보드별 양방향 이동 수를 더하면 마지막 방식은 기존 대비 38승 25무 7패다. 동일한 폭에서 계산이 느렸다. 16비트 표와 수평 타일 쌍의 인덱스 재사용으로 개선했다. 720,000개 입력에서 최적화 전후 정수 점수가 모두 일치했고 원래 C++과 파이썬도 360,000쌍의 점수 차이가 동일했다. 4회씩 여섯 묶음을 번갈아 실행한 점수 계산 합계는 4.989초와 2.950초다. 탐색 전체의 속도는 따로 측정했다.

[800문제 실험](https://github.com/Neogr1/24-Puzzle/actions/runs/50979798576)에서는 5초 대조군 9와 인접 목적지 버전이 동일한 빔 폭과 방향 순서를 사용한다. 추가 특징을 어려운 경로에서만 학습한 점수가 17, 두 종류의 학습 결과를 1대 1로 더한 점수가 18이다. 사전에 주 비교로 정한 19는 어려운 쪽 계수에 3을 곱한 뒤 일반 쪽 계수를 더한 것이다. 별도 10초 방식 20은 세 점수와 주기적 방향 전환을 미리 정한 순서로 사용한다. [패스 순서](../neighbors/ten.hpp)를 고정한 뒤 전체 입력을 한 번씩 풀었다.

## 재검증과 재현

저장소 최상위에서 Linux, GCC C++20, zlib, Python 3을 사용한다. 저장된 CSV만 재검증하려면 Python과 NumPy가 있으면 된다. 스크립트의 assert가 작동하도록 Python 최적화 옵션을 끈다.

~~~sh
bash research/diversity/recheck.sh
~~~

훈련부터 반복할 때는 NumPy와 SciPy, 6666 기본 그룹 네 개와 여섯 패치가 필요하다. [기존 준비 절차](../rank/README.md)를 따라 db와 train.bin을 준비한다. 저장된 정수 계수로 탐색만 실행할 때는 훈련이 필요 없다. 구현과 컴파일러 버전 차이로 새로 학습한 계수와 탐색 경로는 달라질 수 있다. 재훈련은 별도 작업 사본에서 실행한다.

~~~sh
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
g++ -O3 -march=native -std=c++20 -Isrc research/diversity/challengers.cpp -lz -o challengers
./challengers 1200 <research/rank/training.txt >hard.bin
python3 research/rank/fit.py hard.bin research/diversity/delta.txt
python3 research/diversity/offline.py train.bin hard.bin
python3 research/neighbors/fit_edges.py hard.bin research/neighbors/edges.txt
python3 research/neighbors/fit_edges.py train.bin research/neighbors/easy.txt
python3 research/neighbors/offline.py train.bin hard.bin
g++ -O3 -march=native -std=c++20 -Isrc research/neighbors/screen.cpp -lz -o edge_screen
./edge_screen check <hard.bin >edge.bin
python3 research/neighbors/check.py hard.bin edge.bin
./edge_screen <benchmarks/relative_full/screen.in >edges.csv
python3 research/neighbors/report.py edges.csv
g++ -O3 -march=native -std=c++20 -Isrc research/neighbors/bench.cpp -o edge_bench
./edge_bench <hard.bin
~~~

21개 실패 사례에 대한 탐색만 반복하려면 아래 명령을 사용한다. 임시 출력은 저장된 자료와 다른 경로를 사용한다. probes.py에 조각들을 인자로 주면 기존 요약 CSV를 교체하므로 새로 집계할 때는 별도 작업 사본을 사용한다.

~~~sh
python3 research/diversity/select_misses.py >cases.in
for test in probe advanced; do
  g++ -O3 -march=native -std=c++20 -Isrc research/diversity/$test.cpp -lz -o $test
  ./$test 7 $test <cases.in
done
~~~

시간 제한을 둔 평가의 전체 명령은 두 워크플로에 있다. 충분한 메모리와 논리 CPU를 확보하고 workers 값을 조절한다. 아래 예에서는 각 모델에서 보드 한 개당 CPU 하나, 한 번에 최대 네 보드를 실행한다. 원자료의 board id 및 opt는 같은 보드의 결과를 연결하고 검증하기 위한 값이다. 새 퍼즐에서는 opt를 -1로 두면 된다.

~~~sh
workers=4
mkdir -p result640 result800 result10
python3 research/diversity/corpus.py >set640.in
python3 research/neighbors/boards.py >set800.in
g++ -O3 -march=native -std=c++20 -DWITH_ATLAS -DWITH_LOCAL_RANK -DWITH_CHALLENGERS -Isrc research/phase/duel.cpp -lz -o duel640
./duel640 13 "$workers" 0 640 result640/long_0 <set640.in
./duel640 14 "$workers" 0 640 result640/short_0 <set640.in
python3 research/diversity/validate.py result640
g++ -O3 -march=native -std=c++20 -DWITH_ATLAS -DWITH_LOCAL_RANK -DWITH_NEIGHBORS -Isrc research/phase/duel.cpp -lz -o duel800
./duel800 15 "$workers" 0 800 result800/edges_0 <set800.in
python3 research/neighbors/validate_edges.py result800
./duel800 16 "$workers" 0 496 result10/ten <set800.in
~~~

공개된 최종 CSV는 압축을 푼 각 실행의 long.csv, short.csv, edges.csv에서 방식별로 분리했다. 연구용 작업 사본에서만 아래 가져오기 명령을 쓴다. 이 명령은 해당 위치의 저장소 CSV를 교체한다.

~~~sh
python3 research/full/fresh.py >repeat.in
./duel640 13 7 0 56 repeat <repeat.in
python3 research/diversity/report.py --import-run result640 --import-local repeat_*.csv
python3 research/neighbors/check_run.py --import-run result800 --import-ten result10/ten_*.csv
~~~

## 30초에서 남은 네 문제의 추가 시험

30초 실험이 끝난 직후 공개와 Korf 자료에서 일치하지 않은 네 보드만 추렸다. 상한은 30초 모델이 이미 찾은 경로의 길이다. 각각 세 점수와 열두 가지 폭 및 방향 전환 조합을 따로 실행한다. 시간 예산을 추가로 쓴 사후 분석이다. 세부 결과의 variant 0, 1, 2는 각각 인접 목적지 점수 17, 18, 19에 해당한다. first 0은 역방향에서 출발, 181은 끝까지 정방향이다. 음수이면 역방향으로 출발해 절댓값만큼 이동했을 때 정방향으로 전환한다. period는 두 탐색 방향을 바꾸는 간격이다. 빈 path는 이 조합이 상한보다 짧은 해를 찾지 못했다는 뜻이다.

~~~sh
python3 research/neighbors/rescue_inputs.py >rescue.in
g++ -O3 -march=native -std=c++20 -Isrc research/neighbors/rescue.cpp -lz -o rescue
./rescue 6 rescue <rescue.in
python3 research/neighbors/check_rescue.py rescue_*.csv
~~~
