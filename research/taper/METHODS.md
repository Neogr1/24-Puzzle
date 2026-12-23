# 후보 폭 축소와 다양성 실험

[실험 결과](README.md) · [정식 목표](../transfer/PROTOCOL.md) · [측정 파일](../../benchmarks/relative_taper)

## 무엇을 바꿨나

직전의 [경로 추적](../transfer/trace.py)에서 다양성 벌점을 제거했을 때 특정 최적 경로가 사라졌던 일곱 입력을 사용했다. 같은 채점식과 전환 규칙에서 후보 폭을 계속 유지하거나 깊이 16부터 72까지 4단위로 시작점을 바꾸고 폭을 8분의 1, 32분의 1로 좁혔다. 깊이는 이미 이동한 수다. 깊이 d에서 생성하는 다음 층부터 폭을 줄인다. 조상 그룹의 해시 계산은 원래 폭을 유지하므로 이전 층의 서로 다른 조상을 임의로 합치지 않는다. 7 × 31 = 217회다.

두 번째 진단은 같은 보드에서 폭 여섯 가지, 벌점 가중치 열 가지, 그룹 두 가지를 조합했다. 가중치 0은 그룹에 관계없이 같은 방식이므로 840회 중 42회는 중복 대조 실험이다. 그룹 번호 1과 2는 3수 전과 8수 전의 공통 조상, 3은 네 모서리의 배치 해시다. 각 층에서 그룹 안의 순위 r에 따른 추가 점수는 가중치 × ⌊log₂ r⌋이다. 점수가 작을수록 먼저 남긴다. 두 진단은 최적 길이보다 2수 긴 초기 상한을 받는다. 시한을 두지 않았고 실제 5초 성적에 포함하지 않았다. 빈 경로는 더 짧은 해를 얻지 못한 경우다.

28번은 25번과 똑같이 시작한다. 공통 네 패스와 추가 아홉 패스 이후에 27번의 다양성 탐색을 앞당기고 일부 패스에서는 후반 폭을 줄인다. [실제 순서](schedule.hpp)는 모든 문제에 동일하다. 28번은 첫 진단을 근거로 설정했고 두 번째 가중치 실험에 앞서 고정했다. 여러 요소가 동시에 변경되어 5초 차이를 특정 변화 하나에 귀속할 수 없다.

## 입력과 측정

저장소의 [직전 비교 자료](../transfer/README.md) 1,036개와 새 균일 무작위 200개다. 학습, 공개, 무작위 개발 자료와 겹치지 않는지 확인하고 정식 검증용 생성기에서도 새 200개를 제외했다. 모든 입력의 기준 길이 필드에 -1을 쓰고 같은 논리 CPU에 고정한 워커에서 순서를 번갈아 측정한다. 경로를 독립적으로 재생하고 두 모델이 반환한 길이의 차이와 시간 초과를 검사한다. PDB 준비는 측정에서 제외했다. RSS는 같은 워커에서 실행한 이전 모드의 영향도 받는 누적 최고치다.

공개 496개와 Korf 50개만 기준 최적 길이와 비교한다. 기존 예비 480개에서는 25번과 28번, 이전 23번과 30초 모델 12번, 알려진 섞기 길이 중 가장 작은 값을 참고로 쓴다. 새 200개는 두 모델끼리만 비교한다. 이전 진단용 열 개는 별도 집계한다. 새로운 200개는 정식 검증 자료가 아니다.

## 재현

저장소 루트에서 Python 3으로 다음 명령을 실행하면 DB 없이 모든 경로를 검증한다. assert를 비활성화하지 않는다.

~~~sh
python3 research/taper/report.py
~~~

실제 탐색은 [DB 준비 절차](../diversity/RUN.md)를 따른다. 원본 파일을 보존하려면 별도 사본에서 실행한다. C++20, zlib, 리눅스가 필요하다. 워커 수를 가용 CPU에 맞춘다.

~~~sh
python3 research/transfer/trace.py --input >trace.in
for name in probe strength paired; do
    g++ -O3 -march=native -std=c++20 -Isrc research/taper/$name.cpp -lz -o run_$name
done
./run_probe 8 cut <trace.in
python3 research/taper/measure.py cut_*.csv
./run_strength 8 force <trace.in
python3 research/taper/weights.py force_*.csv
python3 research/taper/paired.py >taper.in
mkdir -p results
./run_paired 0 4 0 1236 results/trial_0 <taper.in
python3 research/taper/paired.py results
~~~

## 대칭 보드 검사

주대각선에 따라 보드 위치와 타일의 목표 위치를 함께 전치한다. 목표 상태는 그대로이고 상하좌우 이동은 각각 좌우상하로 바뀐다. 변환한 기존 경로도 재생해 같은 길이로 해결할 수 있는지 검증한다. 같은 상한과 점수 정책에서 원래 폭으로 다시 풀고, 반환된 문자열이 달라도 길이가 같으면 성공으로 센다. 정답 거리와 구조가 같은 보드이므로 새로운 무작위 입력으로 세지 않는다.

~~~sh
python3 research/taper/mirror.py --input >mirror.in
g++ -O3 -march=native -std=c++20 -Isrc research/taper/mirror.cpp -lz -o mirror
./mirror 7 mirrored <mirror.in
python3 research/taper/mirror.py mirrored_*.csv
python3 research/taper/mirror.py
~~~

## 29번 후속 실험

28번 실험 후 25번의 기존 패스 네 개와 추가 탐색 열두 개를 남겼다. 29번은 그 뒤에 40수에서 폭을 줄이는 두 탐색과 양쪽 끝의 평가를 넣었다. 28번 실험과 같은 1,236개를 다른 순서로 섞어 25번과 다시 비교한다. 앞서 사용한 200개는 이때부터 개발용이다. 독립적으로 뽑은 균일 무작위 80개는 로컬 CPU에서 따로 비교한다. 이들 80개 역시 정식 검증에서 제외한다. 모델 간 시간 비교는 같은 작업 안에서만 한다. 모든 방식은 정답 정보와 문제 번호를 탐색에 사용하지 않는다.

~~~sh
g++ -O3 -march=native -std=c++20 -Isrc research/taper/reserve.cpp -lz -o reserve
mkdir -p second
python3 research/taper/reserve.py >reserve.in
./reserve 0 4 0 1236 second/trial_0 <reserve.in
python3 research/taper/reserve.py second
python3 research/taper/new80.py --input >new80.in
./reserve 0 8 0 80 newtest <new80.in
python3 research/taper/new80.py newtest_*.csv
python3 research/taper/new80.py
~~~
