# 24퍼즐의 양방향 탐색 순서 학습

공개 496문제의 정답 길이는 검증에만 쓴다. 모델은 상대 순열에 들어 있는 두 쪽의 국소 모양을 동시에 평가한다. 최적성 판단과 가지치기에는 기존의 허용적 하한만 쓴다. 여기서 최적 길이 일치는 이미 알려진 이동 수와 같다는 뜻이다. 탐색이 그 길이의 최적성을 증명한 경우는 별도로 센다.

## 학습 자료와 목적 함수

[학습 원본](training.txt)은 이전에 무작위 순열에서 찾았던 300개 경로다. 각 줄에는 표본 ID, 이동 문자열, 입력 상태 25칸이 있다. 이 경로가 전부 최단이라고 가정하지 않는다. U 100개, F 100개, H 1~70번을 학습에 쓰고 H 71~100번은 분류 평가에 남긴다. 이전의 무작위 테스트 U, F, H는 이후 이 모델의 독립 성능 평가 자료로 재사용하지 않는다. 각 보드에서 1,200쌍씩 뽑는다.

1. 실제 해에서 연속 구간을 고르고, 순방향과 역방향 중 하나를 고른다. 구간의 끝을 새로운 목표 상태로 삼는다.
2. 같은 출발점에서 같은 수만큼 이동한 두 상태를 만든다. 하나는 원래 경로를 1~13수 따른다. 다른 하나는 첫 방향을 바꾸고 즉시 되돌리기를 피한다. 맨해튼 거리를 줄이는 수가 있으면 67%의 확률로 그중에서 고른다. 나머지는 가능한 후보에서 무작위 선택한다.
3. 두 상태에서 목표까지의 비용을 각각 선형 모형으로 추정한다. 원래 경로의 점수가 낮아지도록 두 점수 차이에 로지스틱 손실과 L2 규제를 적용한다. 우회한 쪽에도 동등하거나 더 짧은 해가 있을 수 있어 이 자료는 약한 감독 신호다.

특징은 6666 두 분할의 큰 값과 작은 값, 타일별 위치와 목적지 쌍, 2×2 모양이다. 위치와 목적지 쌍은 회전과 반사를 공유한다. 각 칸에서 목적지로 가는 행·열 차이의 부호 조합 아홉 가지와 빈칸을 숫자 0~9로 표시한다. 이 네 자리 숫자를 2×2 창마다 읽고 회전·반사로 같은 경우를 묶는다. 상대 순열을 뒤집은 경우에도 같은 표를 쓴다. 보드 한 쌍당 16개씩 총 32개 창이다. 빈칸은 두 방향에서 위치가 다르므로 각각 다시 표시한다.

훈련 시 총 1,423개 계수를 사용한다. 탐색할 때는 미리 회전·반사 대칭을 풀어 정수 표로 저장한다. 두 6666 점수의 계수는 660, 596이다. 정수화 배율은 1,024다. 매 노드에서 추론 라이브러리를 호출하지 않는다. 강한 패턴 하한을 갖는 후보도 학습 점수에 따라 살아남을 수 있다. 가지치기와 탐색 순서의 역할은 분리했다.

## 재현

리눅스, C++20, zlib, Python과 NumPy, SciPy를 사용했다. 실험 시 NumPy 2.3.5, SciPy 1.17.0을 사용했다. 저장소 루트에서 실행한다. 기본 6666 네 그룹과 패치 여섯 개를 모두 준비한다. GitHub 실험이 참조한 아티팩트가 만료되면 [기존 설명](../relative_beam.md)에 따라 6666 기본 그룹을 0부터 3까지 모두 만들고, 같은 설명에 있는 패치 여섯 개를 생성한다. 기존 DB를 덮어쓰지 않도록 비어 있는 작업 디렉터리에서 시작한다.

~~~sh
g++ -O3 -march=native -std=c++20 -Isrc research/rank/pairs.cpp -lz -o pairs
./pairs 1200 <research/rank/training.txt >train.bin
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
python3 research/rank/fit.py train.bin fitted.txt
python3 research/rank/fit.py train.bin tiles-only.txt tiles
g++ -O3 -std=c++20 -Isrc research/rank/test.cpp -o test_rank
./test_rank <train.bin >cpp.bin
python3 research/rank/check.py train.bin cpp.bin research/rank/weights.txt
g++ -O3 -march=native -std=c++20 -Isrc research/rank/screen.cpp -lz -o screen
./screen <benchmarks/relative_full/screen.in >screen.csv
./screen research/rank/tiles.txt <benchmarks/relative_full/screen.in >tiles.csv
python3 research/rank/screen_report.py
~~~

스크립트의 검증에는 Python assert를 사용하므로 최적화 옵션 -O를 붙이지 않는다. 입력은 내부 표기로 0~23이 타일, 24가 빈칸이다. 이동 문자는 빈칸의 방향이다. 학습용 원본을 추출한 프로그램은 [sources.py](sources.py)다. 과거 GitHub Actions의 세 결과 디렉터리를 U, F, H 순서로 넘긴다.

## 탐색 재현과 CSV 해석

~~~sh
g++ -O3 -march=native -std=c++20 -Isrc -DWITH_ATLAS -DWITH_LOCAL_RANK research/phase/duel.cpp -lz -o duel
grep -v '^#' benchmarks/deepcubea496.txt >public.in
./duel 7 1 0 496 pair <public.in
./duel 8 1 0 496 rank <public.in
./duel 10 1 0 496 learned <public.in
python3 research/full/fresh.py >fresh.in
./duel 9 1 0 56 five <fresh.in
./duel 11 1 0 56 sample <fresh.in
~~~

인자 순서는 모드, 병렬로 처리할 서로 다른 문제 수, 입력의 시작 인덱스, 끝 인덱스 직전까지의 범위, 출력 접두어다. 각 문제는 단일 논리 CPU에서 처리한다. 각 줄은 문제 번호, 알려진 길이 또는 -1, 보드 25칸이다. 풀린 상태를 제외한 연구용 입력에 맞춘 실행기다.

| 실행 모드 | CSV mode | 설명 |
|---|---|---|
| 4 | 0 | 5초 Guard100 대조군만 실행 |
| 7 | 0, 7 | Rev8과 캐시를 쓴 임의 빈칸 역방향 탐색, 각 30초 |
| 8 | 0, 8, 9 | Guard100 방식, 캐시 양방향, 학습 점수를 쓴 캐시 양방향, 각 5초 |
| 9 | 9 | 5초 학습 버전만 단독 실행 |
| 10 | 0, 10 | Rev8과 학습 점수를 넣은 30초 탐색 |
| 11 | 11 | 10번의 학습 방식만 별도 실행 |

30초 모드 0과 7의 beam 필드는 5초 정방향 해다. 7의 relative는 폭 32,768로 역방향 시작과 8수 후 방향 전환을 시도한 뒤의 길이다. 그때 새 경로가 8수 이내 모서리를 지나면 남은 역방향 시간을 해당 지점의 풀이에 사용한다. 나머지는 원래의 전체 시작 상태로 돌아가는 가중 탐색에 사용한다. corner 필드는 최초 정방향 경로에서의 12수 이내 모서리 위치다. 늦게 다시 고른 위치를 뜻하지 않는다.

모드 8, 9, 10, 11에서 beam은 첫 패스, relative는 네 번째 패스까지의 최단 길이다. 그 전에 하한에 도달하거나 시간이 끝나면 그때까지의 결과다. 8과 9는 폭과 방향 전환 순서가 같으며 점수만 다르다. 모드 10과 11에서 rev는 최대 13초 동안 양방향 패스를 한 뒤의 길이다. 남은 시간은 기존 정방향 Anytime 탐색에 쓴다. 5초 모드의 100ms와 30초 모드의 250ms는 반환 여유다. 라이브러리 로딩과 DB 준비 시간은 제한에서 제외한다. rss_kib는 워커의 누적 최대 RSS이므로 한 프로세스에서 교대로 실행한 모델의 메모리를 개별적으로 분리할 수 없다.

[원자료](../../benchmarks/relative_full)와 [분석](../full/analyze.py)을 함께 참조한다. 30초 제한의 두 실험은 별도 실행이다. 각 실험에서 교대로 실행한 대조군과 비교해야 한다. 독립 무작위 56개의 30초 학습 방식은 별도 배치다.
