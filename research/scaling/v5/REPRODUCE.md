# 재현 절차

저장소에서 research/scaling/v5로 이동한다. 별도 복사본을 권장한다. 실행하면 원시 로그가 덮어써진다. Linux, g++ C++20, Python 3, 논리 CPU 번호 0~8, taskset을 사용했다. /tmp/deep은 README에 고정한 DeepCubeA 커밋의 data 및 results 디렉터리를 포함하는 체크아웃이다. 출력 경로는 빈칸의 이동 방향이다. 코드가 상대경로로 계수를 읽으므로 실행할 때도 이 폴더를 유지한다.

## 저장한 결과만 재검사

```bash
python3 measure.py all /tmp/deep
python3 matched.py check /tmp/deep
python3 retest.py check /tmp/deep
python3 diagnose.py check /tmp/deep
```

## 단일 모델 실행

```bash
g++ -std=c++20 -O3 -march=native solver.cpp -o /tmp/solver
awk -F, 'NR==2{print $1,1,$2}' test/input7.csv | /tmp/solver 7 4.70
```

입력 한 줄은 ID, 설정 번호 1, 행 우선 타일 번호다. 타일은 0부터 시작하며 마지막 번호가 빈칸이다. 35는 폭 6, 48은 폭 7이다. 재학습 모델은 next.cpp를 사용한다. 각 실행에는 이전 v4의 rank6.inc, rank7.inc와 현재 폴더의 lut 및 phase1 표가 필요하다. next.cpp는 refined의 대응 표도 읽는다.

## 전체 비교 재실행

```bash
bash reproduce.sh /tmp/deep
bash development.sh
```

첫 스크립트는 보존한 학습 경로를 사용해 계수부터 다시 만들고, 두 번째는 개발 후보를 재생한다. 학습 경로 생성까지 다시 하려면 첫 명령 앞에 REGENERATE=1을 붙인다. 실행 시간에 따라 같은 탐색에서 다른 경로가 선택될 수 있다. 기존 경로 고정 시에도 컴파일러의 난수 평가 순서와 부동소수점 차이에 유의한다. 개발 로그는 dev.csv, plans.csv, ens.csv, retrain.csv, screen.csv에 합쳤다. 학습 입력은 train6.txt와 train7.txt, 두 번째 세대는 second6.txt와 second7.txt다.

추가 승리 재실행은 python3 retry.py run /tmp/deep으로 수행한다. 이때 /tmp/next 실행 파일이 필요하다.
