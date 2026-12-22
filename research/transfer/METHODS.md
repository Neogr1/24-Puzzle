# 24퍼즐 일반화 실험 재현 방법

[결과](README.md) · [판정 기준](PROTOCOL.md) · [입력별 기록](../../benchmarks/relative_transfer)

## 경로 검증

저장소 최상위에서 실행한다. 검증은 DB가 없어도 된다. Python 3에서 assert를 비활성화하지 않는다.

~~~sh
python3 research/transfer/test_protocol.py
python3 research/transfer/audit.py
python3 research/transfer/witnesses.py
python3 research/transfer/frontier.py
python3 research/transfer/trace.py
~~~

첫 명령은 더미 버전에서 보드 중복, 패리티, 무작위 보드와 두 스크램블의 비율을 검사한다. 합성 점수로 통과 경계, 시간 초과, RSS 초과, 최대 오차, 최적성이 확인된 문제 누락도 검사한다. 두 번째 명령은 탐색 결과의 각 비어 있지 않은 경로를 한 수씩 재생하고 개수, 입력, 점수 분포를 검증한다. 세 번째 명령은 25번의 기존 세 회차와 별도 진단에서 찾은 경로를 모은 파일을 원기록과 대조한다. 각 경로의 source 필드가 원본 CSV를 가리킨다. compact 파일의 ID에서는 회차 곱하기 10,000을 뺀다. 경로는 모두 빈칸 이동 기준이다.

## 자료 구분

- 개발용 진단 19개는 25번이 지난 세 번 중 한 번이라도 최적 길이에 실패한 공개 4개와 Korf 5개, 23번과 25번의 길이가 달랐던 무작위 10개다. 알려진 기준 길이에 2수를 더하거나 무작위 두 결과 중 긴 쪽을 초기 상한으로 제공했다. 해당 상한을 이용한 진단은 실시간 평가에 포함하지 않는다.
- 480문제는 균일 순열 240개와 80수, 300수로 섞은 보드 각 120개다. 입력당 최적 거리를 주지 않는다. 균일 순열은 홀수 패리티일 때 0과 1 두 타일을 맞바꿔 풀 수 있는 순열로 만든다. 섞을 때 직전 이동의 역방향만 금지한다. 섞는 횟수가 길어도 최적 거리가 보장되지 않는다.
- 1,036문제는 공개 496개, Korf 50개, 위 480개와 이전 무작위 10개다. 별도의 10개는 개발에 썼으므로 480개 통계에 넣지 않았다. 모델 간 비교에서 같은 입력은 같은 논리 CPU에서 처리했다. 다른 실험의 실행 시간은 직접 짝비교하지 않는다.
- 480개의 비교 길이는 각 표에 표시한 모델과 알려진 섞기 길이 중 최솟값이다. 확인된 최적 길이는 합법 경로와 가장 강한 하한이 같은 경우만 센다. 5초 모델이 낸 답이 30초 모델보다 짧을 수도 있다. 동일한 초기 보드에서 다른 모델의 하한을 이용해 사후 검증할 수 있다. 경로 재생은 전달받은 정답 정보 없이 수행한다.

## 실험 방법

기존 [DB 및 빌드 안내](../diversity/RUN.md)를 따른다. 아래 명령은 DB를 준비한 리눅스에서 실행한다. 한 워커는 한 CPU에 고정된다. 워커 수는 환경에 맞춰 조정한다. CSV 집계에 새 파일을 전달하면 해당 진단 파일을 교체하므로 별도 작업 사본을 사용한다.

~~~sh
python3 research/transfer/sample.py >transfer.in
head -9 transfer.in >known9.in
awk '$1==143||$1==1048' known9.in >residual.in
probe_run() {
    g++ -O3 -std=c++20 -march=native -Isrc "$1" research/transfer/probe.cpp -lz -o probe
    ./probe 8 "$2" <"$3"
    python3 research/transfer/probe_report.py "$2" "$2"_*.csv
}
probe_run -DPROBE_DUAL dual transfer.in
probe_run -DPROBE_DIVERSITY diverse transfer.in
probe_run -DPROBE_WIDE wide known9.in
probe_run -DPROBE_RESIDUAL residual residual.in
probe_run -DPROBE_SCALE scale known9.in
python3 research/transfer/trace.py --input >trace.in
g++ -O3 -std=c++20 -march=native -Isrc research/transfer/trace.cpp -lz -o tracebeam
./tracebeam 6 traced <trace.in
python3 research/transfer/trace.py traced_*.csv
probe_run -DPROBE_SCALE scale known9.in
~~~

후보를 제거하는 거리 하한은 기존 패턴 DB와 동일하다. 양쪽 끝의 점수를 사용한 실험에서는 같은 상태의 역순열에 대해서도 PDB를 조회한다. 두 조회값은 후보 순위에만 반영한다. 26번은 25번에 PDB의 순위 기여를 뺀 탐색과 양쪽 PDB를 함께 반영하는 탐색을 추가했다.

다양성 실험은 빔이 넘치는 층에서 점수가 낮은 후보부터 정렬한다. 같은 그룹에서 순위가 r이면 ⌊log₂ r⌋에 가중치를 곱해 벌점을 준다. 첫 후보의 벌점은 0이다. 그룹은 빈칸 위치, 3수 또는 8수 전의 공통 조상, 네 모서리 배치의 해시 중 하나다. 모서리 방식의 해시 충돌은 후보의 우선순위에만 영향을 준다. 새 정책은 사전에 고정된 탐색 순서를 모든 입력에 동일하게 적용한다.

폭을 비교하는 진단은 9개 문제에 9개 규칙을 각각 13개 폭으로 적용했다. frontier.py는 각 규칙이 해결한 문제를 비트 집합으로 변환하고 9개 문제 전체에 걸친 노드 확장 수 합계를 최소화한다. 모든 문제에서 설정별 성공이 독립적으로 유지된다고 가정한 계산이다. 실제로 상한이 바뀌거나 종료 시간이 다가오면 성공 집합도 달라진다.

trace.py는 다양성 실험에서 해를 얻은 7문제에 대해 같은 폭과 점수 함수에서 벌점만 제거해 본다. 양 끝에서 이미 둔 수를 빼고 남은 구간의 상대 순열과 빈칸 위치가 빔에 남았는지 매 깊이마다 확인한다. 같은 상태에 이르는 경로가 여러 개라면 하나만 남아도 유지된 것으로 본다. 특정 최적 경로가 탈락해도 최적 길이인 다른 경로가 있을 수 있다. 벌점을 적용한 재실행이 기존 진단 문자열을 그대로 재현하는지도 확인한다.

27번은 동일한 실행에서 25번의 4.9초 탐색 결과를 먼저 기록한다. 남은 시간에 다양성 탐색과 양방향 점수를 추가하고 시작 시각에서 9.9초가 될 때까지 개선한 결과를 기록한다. 중간에 한계에 도달한 탐색은 이미 찾은 경로를 유지한다. 27번의 비교에는 추가 시간과 알고리즘 변화가 함께 들어간다.

~~~sh
for pair in pilot:480 compare:1036 progressive:1036; do
    app=${pair%:*}
    count=${pair#*:}
    mkdir -p "results_$app"
    g++ -O3 -std=c++20 -march=native -Isrc "research/transfer/$app.cpp" -lz -o experiment
    python3 "research/transfer/$app.py" >input.in
    ./experiment 0 4 0 "$count" "results_$app/trial_0" <input.in
    python3 "research/transfer/$app.py" "results_$app"
done
~~~

## 정식 평가

최종 후보가 정해지면 사전에 고정한 전체 커밋 ID를 이용한다. 입력에서 빈칸은 24, 타일은 0부터 23이고 상한 정보는 -1이다. 1차 목표의 정식 평가는 이 단계에서 진행한다. 매번 다른 커밋을 골라 좋은 결과를 선택하지 않는다.

~~~sh
rev=$(git rev-parse HEAD)
for j in 1 2 3; do python3 research/transfer/known.py "$rev" "$j" >"ref$j.in"; done
for j in 1 2; do python3 research/transfer/holdout.py "$rev" "$j" >"new$j.in"; done
~~~

검증기는 각 실행 폴더 아래에 1, 2 또는 3의 회차 폴더, 각 폴더에 revision.txt와 trial_*.csv를 기대한다. known에는 후보만, holdout에는 후보와 12, 23, 25의 기록을 입력한다. 두 명령의 종료 코드가 모두 0이고 CPU 배정 기록까지 확인해야 통과다. 아래 mode는 선택할 후보의 번호다.

~~~sh
python3 research/transfer/known.py "$rev" "$mode" known_results
python3 research/transfer/holdout.py "$rev" "$mode" holdout_results
~~~
