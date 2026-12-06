# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

5×5 슬라이딩 퍼즐을 위한 C++20 Anytime Solver입니다. 제한된 시간과 탐색 레코드 수 안에서 짧은 해를 찾고, 허용적(admissible) 휴리스틱을 통해 최적해의 하한을 계산합니다.

## 웹 실행 환경

Windows, macOS, Linux에서 Docker 및 Compose로 로컬 웹 UI를 실행합니다.

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

[http://localhost:8080](http://localhost:8080)에 접속합니다. 이미지는 C++ 솔버를 빌드하고 55554 PDB를 생성합니다. 실측 기준 추천 모델이 자동 선택됩니다. **PDB 준비** 버튼을 누르면 누락된 그룹을 생성하며, 즉시 실행하려면 빠른 시작을 선택합니다. 생성 데이터는 Docker 볼륨에 저장합니다. 6타일 Zero-Aware 생성은 메모리 사용량이 크므로 대형 구성에는 Docker 메모리 8GB 이상을 권장합니다. 최초 빌드·생성 및 PDB 로딩 시간은 탐색 시간과 별개입니다. `docker compose down`으로 종료하면 볼륨은 유지됩니다.

Docker 없이도 아래 빌드를 수행한 후 `python web/server.py --solver build/puzzle24`로 실행할 수 있습니다(Windows 다중 구성 빌드: `python web/server.py --solver build/Release/puzzle24.exe`). Python 3.10 이상 표준 라이브러리만 사용합니다. 누락된 PDB는 웹 UI에서 생성할 수 있습니다.

1~24 타일과 0 빈칸 또는 CLI 형식 입력, 무작위 보드, 타일 직접 이동, Korf50 / DeepCubeA100 입력, 탐색 옵션, 풀이 애니메이션 및 실행별 비교를 지원합니다. 요청마다 네이티브 솔버를 구동하며 PDB 로딩 및 프로세스 시작 시간은 전체 실행 시간으로 별도 표시합니다. 네이티브 서버는 기본적으로 localhost에 바인딩되며 Docker Compose는 모든 IPv4 인터페이스에 포트를 공개합니다. 클라우드 서비스나 학습 모델은 필요하지 않습니다.

### 실시간 진행 상태 및 풀이 재생

웹 러너는 실제 PDB 생성 BFS 계층, 그룹 완료 수, 파일 로딩, 런타임 인덱스 구축, 탐색 시간 예산, 확장 노드, 현재 최선 해 및 증명된 하한을 표시합니다. 순열 확보율은 Zero-Aware 전체 구축 완료율이 아닙니다. 로딩·탐색·검증 시간을 구분하며, 풀이 경로는 다섯 이동씩 표시하고 각 이동을 클릭하여 해당 단계로 이동할 수 있습니다. 원본 복원은 경로를 삭제하지 않습니다. 네이티브 `--progress` 옵션은 stderr에만 진행 정보를 기록하므로 stdout 결과 형식은 그대로입니다.

### LAN 접속 (Windows, Linux, macOS)

기존 저장소를 업데이트하고 웹 컨테이너를 다시 실행합니다.

```sh
git pull
docker compose up -d --build
docker compose ps
```

기존 `pdb-data` Named Volume은 유지됩니다. PDB를 보존하려면 `docker compose down -v`를 실행하지 마세요.

Docker 호스트에서는 http://localhost:8080, 같은 LAN의 다른 PC나 스마트폰에서는 호스트의 사설 IPv4 주소(예: http://192.168.123.111:8080)로 접속합니다. Windows는 `ipconfig`, Linux는 `ip -4 addr`, macOS는 시스템 설정 → 네트워크 → 연결된 네트워크 → TCP/IP에서 사용 중인 이더넷/Wi-Fi IPv4 주소를 확인합니다. Docker/WSL 가상 어댑터 주소는 사용하지 않습니다.

Windows에서 필요할 경우 신뢰할 수 있는 개인 네트워크에서 **관리자 권한 PowerShell**로 실행합니다.

```powershell
Get-NetConnectionProfile
New-NetFirewallRule -DisplayName "24-Puzzle LAN (TCP 8080)" -Direction Inbound -Action Allow -Protocol TCP -LocalPort 8080 -Profile Private -RemoteAddress LocalSubnet
```

위 규칙은 개인(Private) 네트워크 및 로컬 서브넷에만 적용됩니다. GUI에서는 고급 보안이 포함된 Windows Defender 방화벽 → 인바운드 규칙 → 새 규칙 → 포트 → TCP 8080 → 연결 허용 → 개인 프로필을 선택하고 규칙의 범위에서 원격 IP를 로컬 서브넷으로 제한합니다. Linux/macOS도 필요한 경우 호스트 방화벽에서 TCP 8080을 허용합니다.

호스트에서 `curl http://localhost:8080/api/config`, 다른 기기에서 `curl http://192.168.123.111:8080/api/config`로 응답을 확인합니다(예시 IP는 실제 호스트 주소로 변경). HTTP API는 localhost 및 RFC 1918 사설 IPv4 Host 헤더를 허용하고 POST 동일 출처 검사를 유지합니다. 인증 기능이 없으므로 신뢰할 수 있는 LAN에서만 사용하고 인터넷으로 8080 포트를 포워딩하지 마세요. 로컬 전용으로 되돌리려면 Compose 바인딩을 `127.0.0.1:8080:8080`으로 변경합니다. 접속이 안 되면 Wi-Fi 클라이언트 격리 설정도 확인합니다.

## 벤치마크

### 벤치마크 실행 환경

Quality-v2 기준선 [실험 #47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449), 커밋 `268000d6974d28951c4f40fc85788df8c91f532c6b850711e357489cd921781e`:

| 항목 | 기록된 실행 조건 |
| --- | --- |
| 호스트 | GitHub-hosted `ubuntu-latest`, x86_64 VM |
| CPU | 샤드당 4 vCPU (가상 2코어 × 2스레드), 솔버는 taskset으로 논리 CPU 하나에 고정 |
| CPU 종류 (20개 샤드) | AMD EPYC 9V45 (6), 7763 (5), 9V74 (4); Intel Xeon 8573C (2), 8370C (1), 6975P-C (2) |
| 컴파일러 | GCC 15.2.0 (Ubuntu 15.2.0-16ubuntu1), C++20, CMake Release, -O3 |
| GPU | 사용하지 않음 |
| 모델 | 단일 6666 Zero-Aware, Direct Index, 3bit residual, 전치 대칭, Grouped OPEN, Fast State/Lines, Lazy, Compact Portfolio |
| 제한 | 보드당 500만 레코드, 5/10/20초, 샤드·데이터셋별 프로세스 1개와 PDB 로딩 1회 |
| 실측 최대 RSS | DeepCubeA496 / 10초에서 967.18MiB |
| PDB 로딩 및 시작 | 탐색 시간에는 포함하지 않음. DeepCubeA496 프로세스 20개 전체 오버헤드 238.74초(프로세스당 약 11.94초, 독립적인 로딩 실측값 아님) |

CPU 및 컴파일러 [환경 CSV](benchmarks/quality_v2_environment.csv), [원본 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449/artifacts/15996456073). 해당 실험의 정확한 OS 이미지 버전, 할당 RAM, 클럭 및 호스트 부하는 미기록이며 물리 CPU 사양으로 추정하지 않습니다. 과거 실험은 서로 다른 호스트에서 실행될 수 있습니다. 새 환경 수집 스크립트 `bash tools/capture_benchmark_env.sh`는 OS·커널, CPU/affinity, 가용 메모리/cgroup 한도, 컴파일러/CMake/빌드 옵션, PDB 파일 크기 및 커밋을 기록합니다. 다른 PC에서 비교할 때는 하드웨어/전원 설정, OS, 컴파일러·최적화 옵션, 사용 스레드, 모델 플래그, 코퍼스·PDB, cold/warm 시작, 탐색 시간과 RSS를 구분해 기록하고 동일한 조건에서 3회 이상 측정하는 것을 권장합니다.

### 12+12 초기 거리 추적 실험 결과

[실험 #47673227039](https://github.com/Neogr1/24-Puzzle/actions/runs/47673227039), 320회 전체 경로 검증. Korf50 10초 / 500만 레코드.

| 방식 | 평균 오차 | P95 | 최적 길이 | 초기 최적 그룹 / 100 | 초기 평균 하한 증가 | 평균 준비 초 | Stress30 평균 길이 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 기준선 | 1.993% | **4.35%** | 15/50 | - | - | - | **100.83** |
| Root10 | **1.982%** | 5.83% | **19/50** | 73 | 4.48 | 0.517 | 101.10 |
| Root30 | 2.209% | 5.88% | **19/50** | 81 | 4.80 | 1.148 | 101.37 |
| Alternate10 | 2.360% | 6.25% | 17/50 | 68 | 4.60 | 0.614 | 101.37 |

깊이 12 BFS 검증(42,272개 상태, 141,084개 이동, 무작위 이동 시도 100,000회) 통과. Root10의 정확 접미 witness 적중은 Korf50 전체 62,487회입니다. 초기 하한은 유의미하게 강화되지만 경로 의존 추적은 최초 상태에서 멀어지면 약해질 수 있습니다. 평균 해 길이가 동일하고 P95 및 무작위 품질은 악화되므로 기본 Grouped OPEN 추천을 유지합니다. [CSV](benchmarks/root_pattern_summary.csv). 초기 실패 탐색 정보를 보존하는 후속 실험으로 경로 외 재사용 가능성을 검토합니다.

### 8+8+8 및 7타일 기본 PDB 감사 완료

[실험 #47673967331](https://github.com/Neogr1/24-Puzzle/actions/runs/47673967331): 320회 경로 검증. Korf50 기준선 / 캐시 12+12 / 8+8+8 / 캐시 8+8+8 평균 오차 1.917 / 1.947 / 1.950 / 2.143%, P95 4.44 / 5.61 / 4.35 / 6.25%, 최적 길이 16 / 18 / 16 / 16개. 8+8+8은 초기 그룹 149/150개를 평균 약 0.029초에 정확히 해결했지만 기존 초기 하한 증가량 +0.08에 그쳤습니다. 캐시 12+12의 하한 강화 2,047,429회에도 전체 품질 개선이 없고 Stress30 평균 길이는 모두 기준선보다 깁니다. [CSV](benchmarks/root_eight_summary.csv).

[7타일 감사 #47674165048](https://github.com/Neogr1/24-Puzzle/actions/runs/47674165048): 6666 Zero-Aware / 7665 base / max 결합 Korf50 평균 하한 81.50 / 80.66 / 81.54, Uniform100 81.84 / 81.06 / 81.92; 증분 100만회 0.140677 / 0.103015 / 0.235058초; 로딩 포함 프로세스 Peak RSS 939408 / 6566628 / 7262216KiB. 결합은 1/50, 4/100 루트에서만 개선. 두 감사의 얕은 BFS 및 증분 검증 통과. 더 약한 7665 base는 기본 모델에 적용하지 않고 7타일 정확 빈칸 연결요소 포맷 연구용 파일을 보존합니다. [CSV](benchmarks/seven_audit_summary.csv).

### 투영 상태 공유 하한 캐시 (실험)

`--root-live-cache`는 증명된 추적 하한을 전체 보드가 아니라 대형 패턴의 순서 위치 및 정확한 무료 빈칸 연결요소 기준으로 캐싱합니다. 서로 다른 전체 탐색 경로 및 Workspace 재시작 사이에서도 공유합니다. 그룹당 최대 65,536슬롯 직접 매핑이며 충돌은 정보 삭제만 발생하고 전체 키 비교를 생략하지 않습니다. 부모 확장 시 모든 그룹의 캐시 하한을 확인하고 자식 생성 시 이동 그룹의 기존 추적값·실패 캐시·정확 witness·공유 하한을 결합합니다. 이미 OPEN에 들어간 노드의 하한을 직접 수정하지 않으며 후속 자식 평가에만 반영합니다. 유효 적중, 쓰기, 기존 하한보다 강해진 자식 수 및 증가량을 기록합니다.

직접 실행한 3×3 4+4 독립 정확 투영 BFS oracle(`python3 tools/check_live_root.py`): 그룹당 5,520개 상태, 80,000개 이동 및 160,000회 허용성/홀짝성 검증 통과. 무제한 Python 참조 캐시의 평균 추적 합 6.7693→16.0301, 개선 이동 74,816개. 이는 원리 검증이며 5×5 성능 실측이 아닙니다. [5×5 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-live.yml): 기준선/초기 실패 캐시/공유 캐시/결합, 동일 10초·정방향 500만 레코드, 실제 RSS 및 유효 하한 증가 측정.

### 8타일 그룹 및 실패 탐색 하한 보존 (실험)

`--root-pattern-pdb 444444`는 정확한 4타일 Zero-Aware 부분 패턴 6개를 묶어 8+8+8을 구성하며, 전체 탐색은 기존 6666 PDB를 유지합니다. 8타일 전체 테이블은 만들지 않습니다. `puzzle24 generate --pdb 444444 --zero-aware`로 작은 부분 패턴을 한 번 구축합니다. 남은 그룹에 사용하지 않은 초기 예산을 재배분합니다. 3개 uint8 하한은 32바이트 탐색 레코드 크기를 유지합니다. `--root-cache`는 완전히 소진한 비용 한도만 초기 탐색 TT에 보존합니다. 전체 순서 위치 및 빈칸 연결요소가 일치할 때 실패 한도+2(같은 거리 홀짝성)를 하한에 반영하며 시간 초과 중 완전히 소진된 하위 문제도 사용합니다. 불완전 탐색/해시만 일치한 결과는 사용하지 않습니다. 최적 경로 외 상태의 초기 탐색 정보를 활용하기 위한 실험입니다. 그룹당 최대 65,536개 캐시 항목이며 프로세스 RSS에 포함되지만 정방향 레코드 제한과는 별도입니다.

[비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-eight.yml): 기준선, 캐시 12+12, 8+8+8, 캐시 8+8+8, 동일 총 10초 중 최대 10% 초기 탐색, Korf50/Stress30 320회. 작은 보조 PDB 로딩도 탐색 시간 제외, 전체 프로세스 시간/RSS에는 포함. 검증 전 추천 모델 미변경.

### 입력별 대형 패턴 최적 거리 추적 (실험)

매 노드 상호작용 Probe와 달리 현재 입력의 두 12타일 그룹을 최초에 공동 점유 그래프에서 비용 제한 DFS로 정확 탐색합니다. 두 기존 6타일 Zero-Aware PDB는 초기 탐색의 하한으로만 사용합니다. 해당 그룹의 타일 이동만 비용 1, 나머지 이동은 0이며 목표는 그룹 타일이 제자리에 있고 빈칸이 목표 빈칸 위치와 연결된 상태입니다. 홀짝성 비용 한도를 완전히 소진하면 하한을 올립니다. 시간 초과 시 최적이라고 주장하지 않습니다. 완전히 소진한 하위 문제는 전체 상태 키와 남은 한도로 캐싱하고 초기 탐색 TT는 해제합니다. 최적 그룹 경로의 접미 상태와 정확한 남은 거리를 입력별 witness로 저장합니다.

정방향 탐색은 두 하한을 packed 값으로 추적합니다. 한 타일 이동에서 반대 그룹 값은 유지되고 이동 그룹의 하한은 1 감소(0이면 홀짝성에 따라 1)합니다. 자식의 패턴 위치 및 빈칸 연결요소가 최적 접미 상태와 일치하면 정확한 거리로 복원합니다. 이는 경로 의존 허용적 하한이며 거리의 정확한 미분은 아닙니다. 기존 상태 기반 PDB 및 더 낮은 g 재개방을 유지하고 두 그룹의 하한 합을 기존 휴리스틱과 max 결합합니다. `--root-pattern-percent 10|30 --root-pairing 0|1|2`는 동일 총 탐색 예산의 초기 배분 및 분할입니다. 초기 정확 탐색 실패 시 증명된 하한만 사용합니다. 정확 그룹 수, 초기 하한 증가, 준비 시간/확장 노드, witness 적중, 전체 해 품질을 측정합니다. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-pattern.yml).

직전 Probe 결과 [실험 #47672139334](https://github.com/Neogr1/24-Puzzle/actions/runs/47672139334): 깊이 1/2/3 Korf50 평균 하한 +0.68/0.72/0.76, OwnUniform100 +0.38/0.58/0.64, 루트 평가 약 5~12μs. [CSV](benchmarks/large_pattern_audit.csv). 매 노드 적용하지 않습니다. 이번 입력별 추적은 별도 실험입니다. 12+12 초기 탐색이 너무 비싸면 8+8+8을 후속 후보로 검토합니다.

### Walking Distance 결과 및 대형 패턴 상호작용 연구

[방향별 거리 실험 #47671069463](https://github.com/Neogr1/24-Puzzle/actions/runs/47671069463): 5×5 Walking Distance 65,650,495개 전체 구축, 최대 방향 거리 70, 거리 배열 65,650,495바이트, 인덱스 4,662,360바이트. 구축 7.411초, 최대 RSS 91,396KiB. 구체 상태 BFS 42,272개, 이동 141,084개, 무작위 이동 시도 100,000회 검증 통과.

| 코퍼스 | 평균 LC | WD+방향별 LC/Inversion | 기존 PDB | 결합 | PDB 대비 개선 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Korf50 | 78.14 | 79.02 | 81.50 | 81.58 | 2/50 |
| OwnUniform100 | 78.70 | 79.84 | 81.84 | 82.12 | 11/100 |

[CSV](benchmarks/walking_audit.csv). WD는 경량 독립 휴리스틱으로 가치가 있지만 기존 강한 PDB 대비 초기 하한 이득은 작습니다. 선택적/증분 평가 및 전체 탐색 비교 전에는 모든 노드에 적용하지 않습니다.

12타일 개별 정체성을 유지하는 PDB는 빈칸 연결요소를 제외하고도 P(25,12)=2,490,952,020,480,000개 순위가 필요합니다. 대신 기존 6타일 패턴 두 개의 합을 하한으로 사용하고, 두 패턴이 동시에 점유한 12타일 추상 문제를 제한 깊이로 탐색합니다. 미포함 타일의 이동은 무료이며 빈칸 도달 연결요소를 축약합니다. 공동 점유에서 가능한 단위 비용 이동을 Bellman backup으로 평가하고, 이동한 타일이 속한 패턴의 순위/점유/MD만 갱신합니다. 다른 패턴의 정확한 Zero-Aware 값은 변하지 않습니다. 기본 하한이 0이면 안전하게 0을 반환합니다. 기존 네 그룹을 두 쌍으로 나누는 12+12 조합 세 가지 및 전치 대칭의 최댓값을 사용하고 현재 휴리스틱과 max 결합합니다. 이는 허용적 하한이지 정확한 12타일 전체 테이블은 아닙니다. 13+11, 15+9 등은 다른 부분 패턴이 필요하므로 후속 후보입니다.

`large-pattern-audit`는 Korf50/OwnUniform100에서 깊이 1/2/3의 하한 개선량, 조회 횟수, 계산 시간을 비교합니다. `large-pattern-validate`는 구체 BFS 거리, 홀짝성, 기존 하한 지배 및 무작위 이동 일관성을 검증합니다. 추가 PDB 파일 및 기본 솔버 변경은 없습니다. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-large-pattern.yml)

### 방향별 거리 휴리스틱 연구

Takahashi의 [Inversion Distance / Walking Distance](https://michael.kim/blog/puzzle/)를 5×5로 일반화합니다. 가로 이동은 행 우선 inversion 수를 바꾸지 않고 세로 이동은 최대 4개를 바꿉니다. 열 방향은 위치와 타일 번호를 모두 전치하여 동일 계산을 수행합니다. 방향별 ceil(I/4)를 해당 방향 이동 횟수의 홀짝성에 맞춰 올립니다. MD/PDB와 단순 합산하면 중복 계산되므로 같은 방향 하한은 max, 서로 다른 방향 하한은 합산합니다.

Quality-v2 원본 646개 보드에서 방향별 Inversion + LC는 LC보다 2/646개에서만 개선되며 최대 증가량은 2회입니다. 따라서 Inversion은 진단용으로 유지합니다. [CSV](benchmarks/inversion_audit.csv). 더 강한 후보인 WalkingTable은 목표 행별 타일 개수와 빈칸 행의 추상 상태 전체를 BFS로 계산합니다. 전치된 보드에 같은 테이블을 사용하여 수평 이동 하한도 얻습니다. 65,650,495개 상태를 조합 순위 인덱스로 밀집 저장합니다(거리 배열 약 62.61MiB, 인덱스 별도). `walking-generate`, `walking-validate`, `distance-audit --walking` 실험 명령을 추가하며 일반 솔버의 추천 설정은 변경하지 않습니다. 4×4 회귀 검증은 24,964개 상태 및 최대 방향 거리 35입니다. [검증 및 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-directional.yml).


### Quality-v2 기준선 및 완료된 실험

[실험 #47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449): 746회 전체 경로 검증.

| 코퍼스 / 제한 | 해결 | 최적 길이 | 최적성 증명 | 평균 길이 | 평균 초과 | 최대 초과 | 평균 탐색 초 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| DeepCubeA496 / 10초 | 496/496 | 345/496 | 84 | 90.165 | 0.754 | 8 | 8.762 |
| OwnUniform100 / 10초 | 100/100 | 미확인 | 5 | 103.620 | 미확인 | 미확인 | 9.713 |
| Korf50 / 5초 | 50/50 | 11/50 | 1 | 104.300 | 3.52 | 16 | 4.973 |
| Korf50 / 10초 | 50/50 | 14/50 | 1 | 102.940 | 2.16 | 8 | 9.873 |
| Korf50 / 20초 | 50/50 | 20/50 | 1 | 102.540 | 1.76 | 6 | 19.674 |

[CSV](benchmarks/quality_v2_baseline.csv). 공개 참조 최적 길이 일치율 69.56%, 경쟁 목표 미달. 논문 속도와 동일 하드웨어 비교는 아직 수행하지 않았습니다.

역방향 실험([#47667435530](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435530)): 기준선 1.872%, reverse10 1.951%, reverse20 2.030% 평균 오차. 배정 시간은 상한이며 실제 역방향 평균 시간은 0.045/0.052초입니다. 동적 분할([#47668535344](https://github.com/Neogr1/24-Puzzle/actions/runs/47668535344)): 기준선 2.032%, dynamic 2.077%, dynamic + fingerprint 2.114%; 증분 평가 100만 회 0.150436 → 0.163950초. 초기 하한 평균 증가 Korf50 0.20 / OwnUniform100 0.06회. 두 기법은 선택 옵션 유지. [역방향 CSV](benchmarks/reverse_summary.csv) · [동적 분할 CSV](benchmarks/dynamic_summary.csv).

Compact 생성([#47668838239](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239)): 6타일 그룹 0 기본 거리 127,512,000개 바이트 일치, Zero-Aware 레코드 21,630,269개 압축 해제 SHA-256 일치. 최대 RSS 1,206,948 → 646,192KiB(-46.5%), 경과 시간 115.91 → 124.64초. 7타일 구축은 별도 실험입니다. [CSV](benchmarks/compact_generation.csv)

### Incumbent-bounded DFS 결과

[실험 #47670024057](https://github.com/Neogr1/24-Puzzle/actions/runs/47670024057), 320회 전체 경로 검증(Korf50 및 Stress30, 10초 / 500만 레코드).

| 방식 | 평균 오차 | P95 오차 | 최적 길이 | 평균 확장 노드 | Stress30 평균 해 길이 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기준선 | **1.915%** | **4.44%** | **17/50** | 8,696,538 | **100.57** |
| Polish25 | 2.059% | 5.50% | 16/50 | 13,700,523 | 101.17 |
| Polish50 | 3.135% | 7.62% | 11/50 | 18,763,487 | 101.97 |
| Ascending50 | 3.042% | 7.62% | 12/50 | 18,912,756 | 102.17 |

모든 보드를 해결했지만 확장 노드가 크게 증가한 것과 달리 해 품질은 악화되었습니다. Korf50에서 DFS 단계의 incumbent 개선 횟수는 세 방식에서 각각 0/1/1회였습니다. Ascending50은 최적성 증명 3개로 기준선 1개보다 많지만 전체 해 품질 저하를 상쇄하지 못합니다. Grouped OPEN 추천 유지. [CSV](benchmarks/polish_summary.csv).

### Incumbent-bounded DFS 개선 탐색 (실험)

`--polish-percent 25|50`은 해를 확보한 이후 동일 총 시간 예산의 일부를 제한 깊이 DFS에 배분합니다. Weighted Workspace를 해제하고, U−2 비용 이하에서 증분 PDB, 낮은 h 우선 자식 탐색, 제한 크기 전체 상태 TT를 사용합니다. TT는 직전 이동 및 남은 비용을 포함하고 완전히 탐색한 실패 하위 문제만 저장합니다. 탐색이 완료되지 않은 상태는 가지치기에 사용하지 않습니다. 비용 한도를 모두 탐색하면 홀짝성에 따라 최적해 하한을 올릴 수 있습니다. `--polish-ascending`은 기존 증명된 하한부터 시작합니다. 최초 해가 늦게 발견되면 DFS 예산이 줄거나 없어질 수 있으며 시간 초과 시 기존 해를 유지합니다. [Korf50/Stress30 비교](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-polish.yml).


### 7타일 기본 PDB 구축 성공

[실험 #47668838239](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239), 그룹 `0_1_2_5_6_7_10`: 기본 거리 2,422,728,000개, 추상 상태 확장 4,066,649,868개, 최대 Frontier 459,073,045개(데이터 2,295,365,225바이트), raw 저장 포함 구축 2569.03초, gzip 압축 해제 SHA-256 일치. [Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239/artifacts/15997104604) 전체 크기 659,419,042바이트(메타데이터 포함). 단일 그룹의 결과이며 전체 분할 및 솔버 실행 시간·메모리는 아직 미측정입니다.

[7665 감사 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-seven.yml)는 기존 파일을 재사용하고 raw digest를 확인한 뒤 나머지 기본 그룹을 생성합니다. 기존 6666 Zero-Aware, 기본 7665 및 두 모델의 max 결합의 하한/전체·증분 평가 비용을 측정합니다. `--base-pdb 7665`는 아직 존재하지 않는 7타일 Zero-Aware 파일을 요구하지 않고 결합을 가능하게 합니다. 전체 탐색 실험 전 구체 BFS/증분 검증을 수행하고 환경/RSS를 기록합니다. 기본 모델은 변경하지 않습니다.

### Compact PDB 생성 및 7타일 실험

`--compact-generate`는 순열별 32bit 빈칸 방문 마스크 대신 연결요소별 1바이트 방문 플래그를 사용합니다. 타일 점유 위치 조합별 연결요소를 미리 계산하며 bitmap/popcount 인덱스로 조회합니다. Frontier는 순열 및 연결요소 번호를 5바이트에 저장하고 deque에서 소비합니다. 7타일 점유 조합 480,700개 전체에서 빈 공간 연결요소는 최대 6개입니다. 거리+방문 배열은 기존 표현을 7타일로 확장할 경우 12,113,640,000바이트가 필요한 데 비해 4,845,456,000바이트로 줄어듭니다(Frontier/인덱스 제외).

실험용 7665 분할은 기본 PDB만 지원합니다. 기존 Zero-Aware 파일 형식은 7타일 순위 전체를 표현하지 못합니다. 런타임 잔차 저장은 3/4bit를 지원하며 범위를 초과하면 raw로 유지합니다. [생성 실험](https://github.com/Neogr1/24-Puzzle/actions/workflows/generate-compact.yml)은 6타일 기본/Zero-Aware 전체 출력 일치 및 RSS·시간을 검증한 뒤 가용 메모리·디스크와 Frontier 한도를 확인하여 7타일 그룹 하나의 구축을 시도합니다. 전체 7타일 솔버의 성능은 아직 측정되지 않았습니다.

### 동적 비중첩 PDB 분할 (실험)

기존 6666 및 전치 대칭으로 얻는 8개 6타일 패턴에서 최대 비중첩 조합 10개(완전 분할 2개, 3패턴 조합 8개)를 구성합니다. `--dynamic-partitions`는 각 조합의 PDB 합과 미포함 타일의 Manhattan Distance를 더한 값 중 최대를 사용합니다. 전체 Manhattan Distance에 서로 겹치지 않는 패턴 잔차 합의 최대를 더하는 것과 같습니다. 한 이동의 비용을 중복 계산하지 않으므로 허용적이며 정확한 Zero-Aware 패턴에서는 일관성도 유지합니다. 추가 PDB 파일은 필요 없습니다. 증분 평가에서는 이동 영향을 받는 패턴만 갱신하고 조합 최댓값을 계산합니다. 기존 고정 분할의 Lazy Skip은 이 모드에서 사용하지 않습니다. 전치 대칭이 있는 6타일 Zero-Aware 분할 1~2개를 지원합니다.

[비교 실험](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-dynamic.yml)은 기존 모델, 동적 분할, 동적 분할 + Fingerprint를 Korf50/Stress30에서 동일 10초·500만 레코드로 비교합니다. Korf50 및 OwnUniform100의 초기 휴리스틱 개선량을 별도로 측정하며, 전체/증분 평가 일치, 기존 하한 지배 및 깊이 14 BFS 검증을 수행합니다.


### Grouped OPEN 결과 및 신규 경쟁 목표

[실험 #47664251454](https://github.com/Neogr1/24-Puzzle/actions/runs/47664251454), 320회 전체 해결 및 경로 검증, 10초.

| 구성 | Korf50 평균 오차 | P95 | 최적 길이 일치 | 평균 탐색 시간 | Stress30 평균 길이 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기존 500만 | 2.10% | 5.94% | 16/50 | 9.876초 | 100.63 |
| Grouped 500만 | **1.91%** | **4.35%** | 16/50 | **9.864초** | 100.63 |
| Grouped 800만 | 2.55% | 7.55% | 16/50 | 9.873초 | 100.90 |
| 기존 800만 | 2.71% | 7.48% | 14/50 | 9.884초 | 101.37 |

Grouped 500만은 기존 평균 2% / P95 5% 마일스톤을 달성했으며 실측 추천 구성으로 반영했습니다. 평균 확장 노드는 7,523,791 → 8,700,127(+15.6%)이며, 800만 확대는 해 품질이 악화되었습니다. [CSV](benchmarks/grouped_open_summary.csv)

신규 최종 목표: 공개 참조 코퍼스 기준 자체 솔버 100% 해결, 최적 길이 일치 ≥99%, 평균 초과 이동 ≤0.02회, 최대 초과 ≤2회, 평균 탐색 ≤5초. 중간 경쟁 목표는 ≥97%, ≤0.08회, ≤4회, ≤10초입니다. [벤치마크 프로토콜 v2](benchmarks/PROTOCOL_V2.md)는 DeepCubeA 논문 비교, 평가 데이터 역할, 측정 조건을 정의합니다. 현재 모델을 공개 496개 전체, 자체 균일 무작위 100개, Korf50 시간별 품질 곡선에서 측정합니다.

### Frontier 보존 실험 결과

[실험 #47665479559](https://github.com/Neogr1/24-Puzzle/actions/runs/47665479559), 320회 전체 해결 및 경로 검증. Korf50 10초 / 500만 레코드.

| 구성 | 평균 오차 | P95 | 평균 확장 노드 | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: |
| Grouped 기준선 | 1.993% | 4.35% | 8,326,330 | 965.86 |
| Fingerprint | 1.955% | 4.44% | 8,795,228 | 963.70 |
| Reclaim | 2.118% | 5.50% | 7,843,360 | 979.91 |
| 결합 | 2.116% | 5.71% | 8,860,647 | 979.75 |

Reclaim은 재시작 122 → 61회로 감소했지만 해 품질은 악화되었습니다. Fingerprint는 후속 후보이며 이전 Grouped 평균 1.910% 기록을 추천으로 유지합니다. [CSV](benchmarks/reclaim_summary.csv).

### 목표 지향 역방향 Frontier (실험)

`--reverse-percent 10`, `--reverse-percent 20`은 단일 CPU 탐색 시간과 레코드 예산의 일부를 목표 상태에서 입력 방향으로 진행하는 역방향 Weighted Search에 할당합니다. 임의 목표용 Manhattan/LIS를 사용하고 남은 시간 및 레코드로 정방향 PDB 탐색을 진행합니다. 동일한 전체 상태를 발견하면 저장된 유효 접미 경로를 결합합니다. 역방향 경로는 최적임을 가정하지 않으므로 만남만으로 정방향 상태를 제거하지 않으며 기존 정방향 허용적 하한을 유지합니다. 동시 MM/NBS나 최적 양방향 탐색과 구분되는 비대칭 2단계 실험입니다. [240회 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reverse.yml)는 만남 횟수, 역방향 노드·시간 및 해 품질을 기록하고 모드 순서를 교차 배치하며 CPU affinity 및 동일 총 예산을 사용합니다.

Quality-v2 기준선 Workflow의 Bash 샤드 시작 위치/개수 동시 선언 오류를 수정했습니다. 최초 불완전 실행은 유효한 평가로 사용하지 않습니다.

### Frontier 보존 및 Fingerprint Index (실험)

`--reclaim-open`은 레코드 한도에서 개선 가능성이 남은 모든 OPEN과 부모 경로를 보존하면서 불필요한 중복 검사 레코드를 회수합니다. 20% 이상 회수하지 못하면 기존 재시작으로 돌아갑니다. best-g, Grouped OPEN 및 하한 Bucket을 재구성하고 최선 해와 하한을 유지합니다. `--fingerprint-index`는 32bit 슬롯의 상위 9bit에 해시 태그를 저장해 불필요한 상태 비교를 줄이며, 태그 일치 시 전체 상태를 확인합니다. Compact Index 및 8,388,607개 이하 레코드에서 사용할 수 있습니다. Korf50/Stress30 500만·10초에서 각각 및 결합 효과, RSS, 재시작 및 회수량을 비교합니다. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim.yml)


### Hybrid 탐색 결과 (Korf50)

[실험 #47656385821](https://github.com/Neogr1/24-Puzzle/actions/runs/47656385821), 250개 해 경로 검증, 보드당 10초.

| 구성 | 평균 오차 | P95 | 최적 길이 일치 | 평균 탐색 시간 |
| --- | ---: | ---: | ---: | ---: |
| Portfolio 단일 500만 (재측정) | 2.69% | 6.67% | 14/50 | 9.940초 |
| Stitch | 2.65% | 6.67% | 14/50 | 9.936초 |
| Perimeter | 2.61% | 6.67% | 14/50 | 9.936초 |
| Hybrid 단일 | 2.65% | 6.67% | 14/50 | 9.938초 |
| Hybrid 다중 300만 | **2.60%** | **6.25%** | 13/50 | 9.944초 |

[CSV](benchmarks/hybrid_summary.csv). 최고 평균 오차 기록은 기존 Portfolio 단일 500만의 2.26%이며 같은 구성의 재측정은 2.69%입니다. 웹 모델 선택기는 Korf50 전체 해결 기록을 평균 오차, P95, 시간 순으로 정렬하고 재측정을 별도로 표시합니다. 추천 모델은 PDB 준비 전에도 기본 선택되며, 빠른 시작은 준비된 작은 PDB를 사용합니다. 대용량 PDB는 사용자 요청 시에만 생성합니다.

### Packed State 및 하한 Bucket 결과 (Korf50)

[실험 #47657714952](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952): 200개 해 경로 검증, 단일 6666 Zero-Aware Direct + Lazy, 3bit PDB, Adaptive Portfolio, 500만 레코드, 보드당 10초.

| 구성 | 해결률 | 평균 오차 | P95 | 최적 길이 일치 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 50/50 | 2.87% | 7.48% | 13/50 | 9.921초 | 5,176,774 |
| Fast State | 50/50 | 2.49% | 6.25% | 14/50 | 9.913초 | 5,930,451 |
| Lower Buckets | 50/50 | 2.68% | 7.34% | 13/50 | 9.892초 | 5,615,408 |
| Combined | 50/50 | **2.26%** | **6.25%** | **15/50** | **9.879초** | **6,427,337** |

결합 방식의 평균 확장 노드는 동일 실험 Baseline보다 24.2% 증가했습니다. 깊이 14까지 218,893개 상태, 728,278개 이동 및 100,000회 무작위 이동 시도 검증을 통과했습니다. 평균 오차 2%, P95 5% 목표는 아직 충족하지 못했습니다. [집계 CSV](benchmarks/fast_state_summary.csv) · [원본 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952/artifacts/15991690067).

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --fast-state --bucket-lower --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Linear Conflict 최적화 결과 (Korf50)

[실험 #47658362741](https://github.com/Neogr1/24-Puzzle/actions/runs/47658362741), 200개 경로 검증, 10초 / 500만 레코드.

| 구성 | 평균 오차 | P95 | 최적해 일치 | 평균 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 2.92% | 7.55% | 10/50 | 9.945초 | 4,958,015 |
| Fast Lines | 2.56% | 6.67% | 13/50 | 9.934초 | 5,330,335 |
| Fast State + Bucket | 2.38% | 6.25% | 15/50 | 9.885초 | 6,215,002 |
| 전체 결합 | **2.03%** | **5.71%** | **16/50** | **9.876초** | **6,989,385** |

모든 구성에서 50/50 해결. 전체 결합은 평균 확장 노드 41.0% 증가. 증분 휴리스틱 100만 회는 0.195536초 → 0.149954초로 단축되며 체크섬 81831694가 일치합니다. 깊이 14 검증(218,893개 상태, 728,278개 방향성 이동) 통과. [CSV](benchmarks/fast_lines_summary.csv).

### Potential Search 실험 결과

[실험 #47660554991](https://github.com/Neogr1/24-Puzzle/actions/runs/47660554991): 320회 전체 해결 및 경로 검증, 10초 / 500만 레코드.

| 방식 | Korf50 평균 오차 | Korf50 P95 | 최적 길이 일치 | Stress30 평균 해 길이 | Stress30 평균 오차 상한 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline (Fast All) | **2.11%** | **5.94%** | **15/50** | **100.83** | 11.44% |
| Potential | 4.92% | 10.31% | 9/50 | 104.23 | 14.98% |
| 혼합 | 2.92% | 7.21% | 12/50 | 101.77 | 11.22% |
| 혼합 + 재시작 | 2.70% | 6.19% | 13/50 | 101.63 | **11.09%** |

기존 Baseline이 더 좋은 해 품질을 보였으므로 추천 전략을 유지합니다. Stress30의 실제 최적해는 알려져 있지 않습니다. [Korf CSV](benchmarks/potential_summary.csv) · [Stress CSV](benchmarks/stress30_summary.csv)

### 6타일 Ranking 실험 결과 (Korf50 및 Stress30)

[실험 #47663485038](https://github.com/Neogr1/24-Puzzle/actions/runs/47663485038), 240회 전체 해결 및 경로 검증, 10초 / 500만 레코드.

| Ranking | Korf50 평균 오차 | P95 | 최적해 일치 | 평균 탐색 시간 | Stress30 평균 해 길이 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기존 | 2.111% | **4.35%** | 14/50 | 9.882초 | **100.77** |
| 고정 6타일 | **2.031%** | **4.35%** | **16/50** | 9.880초 | 100.83 |
| 3+3 분할 | 2.112% | 5.94% | 15/50 | 9.881초 | **100.77** |

기존 및 고정 Ranking이 이번 실험에서 P95 5% 목표를 충족했습니다. 반올림 전 평균 오차는 2%를 초과합니다. Stress30 최적해는 미확인입니다. 이전 최고 평균 기록 2.029% 구성을 추천 상태로 유지합니다.

| 연산 실험 | 기존 | 고정 6타일 | 3+3 분할 |
| --- | ---: | ---: | ---: |
| Ranking 200만 회, 3회 중앙값 | 10.823ms | 9.963ms | 6.001ms |
| 증분 휴리스틱 100만 회 | 135.571ms | 137.360ms | 139.594ms |

유효 순열 127,512,000개 전체가 기존 인덱스와 일치하고 휴리스틱 체크섬(81831694) 및 깊이 14 검증(218,893개 상태, 728,278개 이동)을 통과했습니다. 분할 Ranking의 순수 연산 이점은 증분 휴리스틱에 이어지지 않았습니다. 재측정 및 결합 실험 전에는 선택 옵션으로 유지합니다.

[Ranking 집계](benchmarks/rank_summary.csv) · [Stress 집계](benchmarks/rank_stress_summary.csv) · [CI 순수 연산](benchmarks/rank_ci_micro.csv) · [휴리스틱 측정](benchmarks/rank_heuristic.csv).

### Weighted OPEN 그룹화 (실험)

`--grouped-open`은 동일한 (g,h) 노드를 버킷에 묶고 비어 있지 않은 버킷마다 가중 힙 항목 하나만 유지합니다. 동일 버킷에서는 기존 최신 ID 우선 규칙을 유지하며, 가중치가 바뀔 때 전체 레코드 대신 버킷 힙을 재구성합니다. 평가 함수, 동점 순서 및 독립적인 허용적 하한 관리는 동일합니다. Potential 순서와는 함께 사용할 수 없으며 기본값은 기존 힙입니다.

[비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-grouped-open.yml)는 Korf50 및 고정 Stress30에서 10초 제한, 기존/그룹화 힙, 500만/800만 레코드를 교차 비교합니다. 큐 순서 일치, 고정 레코드 예산 탐색 일치 및 독립 BFS 거리 검증을 수행합니다. 성능 향상은 실측 결과로 판단합니다.

### 6타일 순열 Ranking 최적화 (실험)

`--rank-fixed`는 6타일 순열의 기존 사전식 순위를 고정 연산으로 계산합니다. `--rank-split`은 3+3 분할에 384KiB 조회 테이블을 적용하고 POPCNT 호출 수를 줄입니다. 기존 PDB 인덱스와 압축 형식은 그대로 유지하며 다른 크기의 패턴은 기존 Ranking을 사용합니다.

로컬 독립 C++ 실험(GCC -O3, 유효 순열 200만 개, 3회 중앙값): 기존 29.116ms, 고정 연산 24.196ms, 3+3 분할 22.274ms. 체크섬 127509969505357 일치 및 모든 입력 비교 통과. 순수 Ranking 측정으로 전체 솔버 시간과는 다릅니다. [CSV](benchmarks/rank_micro.csv). [전체 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-rank.yml)에서 순열 127,512,000개 전체 검증 및 Korf50 / Stress30 세 구성 비교를 수행합니다.

### 목표 비용 기반 Potential Search (실험)

최초 해 U를 Weighted Search로 찾은 뒤 `--potential`은 OPEN을 h/(U−2−g)로 정렬하고 목표 비용을 초과하는 상태를 후순위로 둡니다. 슬라이딩 퍼즐 해 길이의 홀짝성이 고정되므로 U−2를 개선 목표로 사용합니다. 허용적 하한 관리, 재개방 및 해 경로 검증은 유지합니다. `--potential-mix`는 해 품질 정체에 따라 Potential과 Weighted 순서를 전환합니다. `--stall-restart`는 세 제어 구간 동안 개선이 없고 시간이 충분히 남았을 때 재시작을 허용합니다.

[비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-potential.yml): Korf50과 자체 생성 완전 무작위 풀이 가능 보드 30개(seed 20261206), 동일 10초 / 500만 레코드. 자체 스트레스 세트의 최적해 길이는 알려져 있지 않으므로 해 길이, 증명 가능한 오차 상한, 비교 구성 중 가장 짧은 발견 해 대비 초과분을 측정합니다.

### Linear Conflict 조회 테이블 (구현)

`--fast-lines`는 반복적인 행·열 LIS 계산을 7,776바이트 조회 테이블 및 6진수 기반 증분 인덱스로 대체합니다. 휴리스틱 값은 변경하지 않습니다. [Korf50 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-lines.yml)에서 동일한 탐색 예산으로 네 가지 구성을 비교하고 정확한 거리값 일치를 검증합니다.

### Packed State 및 하한 Bucket (실험)

`--fast-state`는 두 타일 비트 필드의 XOR로 자식 키를 계산하고 빈칸 위치를 저장하며 재개방 상태의 휴리스틱을 재사용합니다. `--bucket-lower`는 허용적 f값 하한 힙을 정수 빈도 배열로 대체하며 확장 및 상태 갱신 시 빈도를 유지합니다. 가중 탐색 우선순위 큐는 그대로 사용합니다. 웹 고급 설정에서 선택할 수 있습니다. [비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-state.yml).


### Portfolio 및 레코드 한도 비교 (Korf50)

[실험 #47654744973](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973). 300회 탐색과 집계 작업이 성공했으며 모든 해 경로를 독립 재생 검증했습니다. 단일 스레드, 보드당 10초입니다.

| 구성 | 평균 오차 | P95 오차 | 최적해 일치 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block 다중, 300만 | 2.91% | 7.55% | 10/50 | 9.967초 | 4,680,806 |
| Direct + Lazy 다중, 300만 | 2.78% | 6.25% | 10/50 | 9.952초 | 5,408,848 |
| Portfolio 다중, 300만 | 2.58% | **5.94%** | 12/50 | 9.941초 | 5,297,508 |
| Direct + Lazy 다중, 500만 | 2.46% | 6.25% | 13/50 | 9.949초 | 5,244,396 |
| Portfolio 다중, 500만 | 2.72% | 7.34% | 13/50 | 9.963초 | 5,083,710 |
| Portfolio 단일, 500만 | **2.26%** | 6.25% | **15/50** | **9.926초** | 6,082,856 |

모든 구성에서 50개를 해결했습니다. 평균 오차는 단일 분할 500만 Portfolio, P95는 다중 분할 300만 Portfolio가 가장 낮습니다. [집계 CSV](benchmarks/portfolio_summary.csv) · [원본 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973/artifacts/15990197622)

평균 오차 기준 최선의 구성:

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Perimeter 및 경로 결합 (실험)

`--perimeter 10`은 탐색 시간 예산 내에서 목표 상태 주변의 정확한 역방향 BFS 테이블을 생성합니다. 정방향 탐색이 해당 상태에 도달하면 최적 접미 경로를 결합합니다. `--stitch`는 제어 구간마다 기존 최선 경로의 중간 상태를 이미 탐색한 best-g 레코드와 대조합니다. 더 짧은 접두 경로를 발견하고 전체 경로의 재생 검증을 통과한 경우에만 교체합니다. 두 옵션은 Adaptive 탐색에서 사용하며 웹 UI에서 Portfolio와 결합해 실행할 수 있습니다.

[동일 Korf50 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-hybrid.yml)는 단일 분할 500만 Portfolio, 두 기법 각각과 결합, 다중 분할 300만 결합을 비교합니다. DeepCubeA396은 최종 평가용으로 유지합니다.


### 직접 조회 / 지연 평가 결과 (Korf50 및 DeepCubeA100)

[실험 #47652196596](https://github.com/Neogr1/24-Puzzle/actions/runs/47652196596), 탐색 750회 전체 해결. 10초, 300만 레코드 기준입니다.

| 구성 | Korf50 평균 오차 | Korf50 P95 | Korf50 평균 확장 | DeepCubeA100 평균 오차 | DeepCubeA100 P95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block, 다중 | **2.77%** | 7.34% | 4,133,707 | 1.13% | 4.40% |
| Direct, 다중 | 2.84% | **7.08%** | 4,453,126 | 1.15% | 4.44% |
| Lazy, 다중 | 2.97% | **7.08%** | 4,627,113 | 1.11% | 4.40% |
| Direct + Lazy, 다중 | 2.89% | 7.34% | 4,816,389 | 1.09% | 4.40% |
| Direct + Lazy, 단일 | 3.00% | 7.55% | 5,954,140 | **1.03%** | **4.26%** |

결합 방식은 Block보다 Korf50 평균 확장 노드가 16.5% 많았지만 평균 해 품질은 소폭 악화되었습니다. Direct/Lazy는 선택 옵션을 유지합니다. [전체 지표 CSV](benchmarks/direct_zero_summary.csv). 두 데이터셋의 깊이 12 정확성 검증을 통과했습니다.

### Adaptive Portfolio (실험)

`--portfolio --adaptive`는 재시작마다 합법 이동의 확장 순서를 바꾸고, 현재 해 개선 및 하한 증가에 따른 보상과 미탐색 가중치 후보에 대한 탐색 보너스로 가중치 편향을 선택합니다. 알려진 최적해는 사용하지 않습니다. 동일한 10초 제한에서 Portfolio 효과와 300만 → 500만 레코드 확대 효과를 분리 비교합니다. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio.yml).


### 외부 최적해 기준 데이터셋

| 데이터셋 | 사례 | 평균 기준 해 길이 | 용도 |
| --- | ---: | ---: | --- |
| Korf50 | 50 | 100.78회 | 개발 및 튜닝 |
| DeepCubeA holdout | 100 | 88.47회 | 외부 평가 |
| DeepCubeA reserve | 396 | 89.65회 | 독립 최종 평가 |
| DeepCubeA 전체 | 496 | 89.41회 | 공개 연구 데이터 재현 |

공개된 496개 해 경로를 모두 재생 검증했습니다. 최적해 길이의 근거는 Agostinelli et al. (2019)의 PDB 기준 결과이며, 이 프로젝트에서 모든 최적성을 다시 증명한 것은 아닙니다. 전체 496개는 두 하위 세트를 포함합니다. 신규 평가 전 고정한 100개를 먼저 비교합니다. [데이터 출처 및 검증](benchmarks/CORPORA.md) · [외부 평가 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-deepcubea.yml)

Zero-Aware 조회는 256개 순열 인덱스 단위의 블록 디렉터리를 이용하여 희소 레코드의 이진 탐색 범위를 줄입니다. 디스크 형식 및 휴리스틱 값은 동일합니다.


### DeepCubeA100 결과

[실험 #47649338954](https://github.com/Neogr1/24-Puzzle/actions/runs/47649338954), 동일 보드 100개, 10초, 300만 레코드. 샤드에서 결과를 복구하고 400개 해 경로를 모두 재생 검증했습니다.

| 구성 | 해결률 | 평균 오차 | P95 오차 | 최적해 일치 | 평균 탐색 시간 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 100/100 | 1.58% | 5.88% | 57/100 | 9.325초 |
| 다중 분할 | 100/100 | 1.50% | 6.06% | 58/100 | 9.306초 |
| Zero-Aware | 100/100 | **1.04%** | **4.26%** | 65/100 | **9.115초** |
| Zero-Aware + 다중 분할 | 100/100 | 1.13% | 4.94% | 65/100 | 9.122초 |

DeepCubeA100에서는 Zero-Aware 두 구성이 평균 2%, P95 5% 목표를 달성했습니다. 난도가 높은 Korf50과 아직 사용하지 않은 DeepCubeA396은 별도로 평가합니다. [집계 CSV](benchmarks/deepcubea100_summary.csv) · [사례별 해 길이](benchmarks/deepcubea100_results.csv).

### Zero-Aware 직접 조회 및 지연 평가

실제 6타일 그룹 `0_1_2_5_6_7` (Artifact 15987406168)의 무작위 순열 인덱스·빈칸 위치 조회 300만 회를 비교했습니다.

| 지표 | 블록 인덱스 | 직접 조회 |
| --- | ---: | ---: |
| 조회 시간 | 0.139130초 | 0.096459초 |
| 인덱스 배열 용량 | 190,973,532B | 120,371,260B |

예외가 있는 20,349,395개 순열 인덱스에 총 21,630,269개 레코드가 있습니다. 대부분 예외가 하나뿐이므로 Bitmap Rank와 32bit 단일 레코드 직접 조회를 적용하고, 복수 연결요소 또는 큰 거리값은 별도 배열에 저장합니다. 구축 시 거리 홀짝성을 확인하며 기존 압축 파일을 그대로 사용합니다. 모든 예외 연결요소 및 추가 조회 300만 회에서 기존 값과 일치했습니다. 위 수치는 단일 그룹 조회 실험이며 전체 탐색 속도는 별도 측정합니다.

`--zero-direct`는 직접 조회를 활성화합니다. `--lazy-partitions`는 부모 휴리스틱 값에 1을 더해도 현재 자식 상태의 하한을 넘지 못하는 Zero-Aware 합산값을 조회하지 않습니다. 두 옵션 모두 기존 최댓값을 정확히 유지하며, 지연 평가 옵션은 A*의 자식 평가에 적용됩니다. [Korf50 / DeepCubeA100 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-direct-zero.yml).

```sh
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Korf50: 10초 해 품질 벤치마크

[GitHub Actions 실험 #47544676580](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580). 표준 보드 50개 전체, 6666 PDB, 150만 탐색 레코드 제한, 단일 스레드. 알려진 최적해 길이는 평가에만 사용합니다.

| 지표 | 고정 가중치 | 적응형 가중치 |
| --- | ---: | ---: |
| 해결률 | 50/50 | 50/50 |
| 최적해와 동일한 길이 | 3/50 | 7/50 |
| 평균 해 길이 | 110.54회 | 104.82회 |
| 실제 평균 오차 | 9.52% | **3.95%** |
| P95 실제 오차 | 23.30% | 9.26% |
| 평균 탐색 시간 | 4.159초 | 10.013초 |
| 평균 확장 노드 | 1,819,467 | 4,816,688 |

평균 실제 오차 5% 이하 목표를 이 데이터셋에서 달성했습니다. [개별 측정값](benchmarks/korf50_full.csv) · [전체 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580/artifacts/15943560963)

### 전체 최적화 비교

[실험 #47547374794](https://github.com/Neogr1/24-Puzzle/actions/runs/47547374794)의 성공한 10개 샤드 Artifact를 직접 집계했습니다. 원래 요약 작업은 실패했습니다. 동일 Korf50, 보드당 10초, 150만 레코드 제한(300만 구성 제외)입니다.

| 방식 | 실제 평균 오차 | P95 오차 | 최적해와 동일 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Adaptive | 4.47% | 9.52% | 6/50 | 10.064초 | 4,812,079 |
| Compact | 3.60% | **7.48%** | 7/50 | 10.005초 | 6,508,927 |
| Compact + 3bit PDB | 3.72% | 7.62% | 7/50 | 10.006초 | 6,066,385 |
| Compact + 3bit PDB (300만) | **3.46%** | 7.69% | **12/50** | 10.007초 | 5,869,285 |
| Compact + 즉시 경로 개선 | 3.52% | 7.62% | 7/50 | 10.003초 | 7,236,412 |

모든 방식에서 50개 보드를 해결했습니다. [집계 CSV](benchmarks/optimization_full_summary.csv). 다음 목표는 실제 최적해 대비 평균 오차 2% 이하, P95 5% 이하, 보드당 약 10초입니다. 현재 최선의 구성은 평균 오차 3.46%입니다.

### Zero-Aware PDB 및 추가 분할

빈칸 접근 가능 연결요소별 정확한 거리가 기존 PDB 최솟값보다 큰 경우에만 희소 레코드를 저장합니다. 거리값 손실이 없습니다. 독립적인 빈칸 명시형 0-1 BFS와 비교한 로컬 검증에서 3타일 303,600개, 4타일 6,375,600개 추상 상태의 거리값이 모두 일치했습니다. 각각 1,448개와 67,651개 상태에서 기존 PDB보다 강한 하한을 제공합니다. 3타일 검증은 CTest에 포함됩니다.

새로운 6타일 분할 `6666b`와 기존 분할의 합산 휴리스틱 및 대각선 대칭값 중 최댓값을 취합니다. `--zero-aware` 사용 시 각 그룹의 `.bin.zero.gz` 파일이 필요합니다. 300만 레코드에서 기존, Zero-Aware, 다중 분할, 두 기법 결합을 비교합니다. [생성 및 벤치마크 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-zero-aware.yml).

```sh
./build/puzzle24 generate --pdb 6666 --zero-aware
./build/puzzle24 generate --pdb 6666b --zero-aware
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --packed-pdb --compact --adaptive --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Zero-Aware 및 다중 분할 결과 (Korf50)

[실험 #47648344624](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624), 보드 50개, 10초, 300만 레코드, Adaptive / Compact / 3bit PDB. 탐색 200회는 모두 완료되었으며 파일명 중복으로 마지막 요약 작업만 실패했습니다. 성공한 샤드 10개의 원본 Artifact를 직접 집계한 결과입니다.

| 방식 | 실제 평균 오차 | P95 오차 | 최적해 일치 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 3.23% | 7.69% | 11/50 | 10.008초 | 6,688,095 |
| Zero-Aware | 3.27% | 7.62% | 9/50 | 10.006초 | 5,514,507 |
| 다중 분할 | 3.40% | 7.69% | 12/50 | 10.009초 | 5,460,649 |
| Zero-Aware + 다중 분할 | **2.98%** | **7.34%** | 11/50 | 9.957초 | 3,907,679 |

모든 구성에서 50개 보드를 해결했습니다. 결합 방식이 가장 좋은 해 품질을 기록했으나 2% / 5% 목표에는 아직 도달하지 않았습니다. 기존 PDB에 추가되는 Zero-Aware 압축 파일은 6666이 269.57MB, 6666b가 272.07MB입니다. 기존 증분 조회 100만 회는 0.129초, Zero-Aware 적용 시 0.278초였습니다. 신규 블록 인덱스는 독립 4타일 추상 상태 6,375,600개 검증을 통과했으며, 6타일 성능은 외부 평가에서 비교합니다.

[집계 CSV](benchmarks/zero_aware_summary.csv) · [사례별 해 길이](benchmarks/zero_aware_full.csv)

### 추가 최적화 비교 (로컬 진단 실험)

Korf 사례 1, 8, 27의 어려운 입력 3개, 10초, 별도 표시가 없는 경우 150만 레코드 제한. 대표 표본은 아닙니다.

| 방식 | 평균 실제 오차 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: |
| 적응형 | 8.59% | 10.115초 | 4,201,146 |
| Compact 인덱스 | **6.74%** | 10.002초 | 5,886,116 |
| 시간 예약형 경로 개선 | 10.61% | 8.660초 | 3,564,144 |
| Compact + 시간 예약형 경로 개선 | 10.64% | 8.509초 | 4,925,660 |
| Compact + 3bit PDB | **6.74%** | 10.002초 | 5,651,006 |
| Compact + 3bit 6666/55554 | 7.97% | 10.004초 | 4,186,793 |
| Compact + 해 발견 직후 경로 개선 | 7.97% | 10.003초 | 6,656,540 |
| Compact + 3bit PDB (300만 레코드) | **2.75%** | 10.003초 | 5,215,938 |

[측정값](benchmarks/optimization_pilot.csv). 3bit PDB는 6666 테이블의 메모리 용량을 510.05MB에서 191.27MB로 줄입니다(탐색 구조 및 로딩 버퍼 제외). 디스크의 기존 압축 파일은 변경하지 않습니다. 시간 예약형 경로 개선은 해 품질이 악화되었으며 남은 시간을 모두 사용하지 않을 수 있습니다. 300만 레코드 구성은 최적해 95, 108, 99회에 대해 각각 99, 108, 103회의 해를 얻었습니다. 전체 50개 검증 후 기본값 변경 여부를 결정합니다.

[전체 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-optimizations.yml)

### 완전 무작위 보드

GitHub Actions [실험 #47541531730](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730). 동일한 풀이 가능 보드 10개, seed 42, 보드별 10초 및 150만 탐색 레코드 제한, 대각선 대칭 적용, 단일 스레드. PDB 로딩 시간은 제외합니다.

| 지표 | 55554 | 6666 |
| --- | ---: | ---: |
| 해결률 | 10/10 | 10/10 |
| 최적성 증명 | 1/10 | 1/10 |
| 평균 해 길이 | 115.4회 | **109.0회** |
| 평균 최적해 하한 | 88.8회 | **91.0회** |
| 평균 상대 오차 상한 | 28.44% | **18.56%** |
| 평균 탐색 시간 | 3.927초 | **3.328초** |
| 평균 확장 노드 수 | 1,997,802 | **1,749,281** |

상대 오차 상한은 각 보드의 (해 길이 / 최적해 하한 − 1)의 평균입니다. 실제 최적해 대비 오차는 이보다 작을 수 있습니다.

| 사례 | 55554 해 길이 | 6666 해 길이 | 55554 하한 | 6666 하한 |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 123 | 121 | 93 | 93 |
| 1 | 137 | 133 | 97 | 99 |
| 2 | 130 | 124 | 94 | 96 |
| 3 | 95 | 93 | 87 | 91 |
| 4 | 68 | 68 | 68 | 68 |
| 5 | 135 | 143 | 99 | 101 |
| 6 | 137 | 117 | 99 | 101 |
| 7 | 79 | 75 | 69 | 73 |
| 8 | 137 | 115 | 97 | 99 |
| 9 | 113 | 101 | 85 | 89 |

[개별 측정값 CSV](benchmarks/ci_6666.csv) · [전체 CI Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730/artifacts/15941931275)

### PDB 저장 용량

| 분할 | 원본 | 무손실 압축 |
| --- | ---: | ---: |
| 444444 | 1.82 MB | 27.84 KB |
| 55554 | 25.81 MB | 533.00 KB |
| 6666 | 510.05 MB | 15.62 MB |

6666은 그룹당 127,512,000개 상태를 저장합니다. 모든 그룹의 최대 MD 차분값은 5입니다. Gzip 압축 결과를 비교하여 3개 그룹에는 3bit Bit Plane, 나머지 1개 그룹에는 Byte 인코딩을 적용했습니다. [그룹별 생성 및 압축 결과](benchmarks/6666_compression.csv).

### 증분 휴리스틱 평가

동일 CI에서 합법적인 이동 100만 회를 평가했습니다.

| 분할 | 전체 재계산 | 증분 평가 | 속도 향상 |
| --- | ---: | ---: | ---: |
| 55554 | 0.254초 | 0.112초 | 2.27배 |
| 6666 | 0.296초 | 0.133초 | 2.22배 |

### Anytime 탐색 재사용

GitHub Actions [실험 #47542921916](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916), 6666, 동일 무작위 보드 10개, 10초 / 150만 레코드.

| 지표 | 재시작 | 재사용 |
| --- | ---: | ---: |
| 해결률 | 10/10 | 10/10 |
| 평균 해 길이 | 109.00 | 109.20 |
| 평균 최적해 하한 | 91.00 | 90.80 |
| 평균 오차 상한 | 18.56% | 19.00% |
| 평균 탐색 시간 | 4.075초 | 3.502초 |
| 평균 확장 노드 | 1,749,281 | 1,482,613 |

[실험 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916/artifacts/15941944100)

## 빌드

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

C++20 컴파일러와 zlib 개발 라이브러리가 필요합니다. Ubuntu에서는 `g++`, `cmake`, `zlib1g-dev`를 설치하면 됩니다. Python 도구에는 NumPy가 필요하며, 선택적으로 신경망을 학습하려면 PyTorch가 필요합니다.

## 실행

보드는 타일 ID 0~24를 각각 한 번씩 포함하며, 24는 빈칸입니다. 목표 상태는 행 우선 순서로 0~24가 배치된 상태입니다. 이동 방향은 빈칸의 이동을 기준으로 합니다.

시간 제한은 PDB 로딩 시간을 제외한 탐색 시간에 적용됩니다. 노드 제한은 RAM 용량이 아니라 유지하는 탐색 레코드 수에 대한 제한입니다.

```sh
echo '0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23' | ./build/puzzle24 solve --seconds 1
./build/puzzle24 bench --count 3 --steps -1 --seed 42 --seconds 10 --nodes 1500000
```

### PDB 생성 및 압축

`--pdb` 옵션을 사용하기 전에 패턴 데이터베이스를 생성합니다.

```sh
./build/puzzle24 generate --pdb 444444
./build/puzzle24 generate --pdb 55554
python -m pip install numpy
python tools/compress.py db/444444/*.bin db/55554/*.bin
./build/puzzle24 verify --pdb 444444
./build/puzzle24 verify --pdb 55554
./build/puzzle24 bench --pdb 55554 --steps -1 --count 3 --seed 42 --seconds 10 --nodes 1500000
```

Gzip 압축 파일만으로도 원본 바이너리 없이 솔버를 실행할 수 있습니다. 생성기는 6666 PDB와 그룹별 생성 옵션인 `--group 0..3`도 지원합니다. [완료된 6666 생성 작업](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730)에서 그룹별 Artifact 4개를 받아 Gzip 파일을 `db/6666/`에 압축 해제하거나 직접 생성합니다.

## 탐색 알고리즘

- Manhattan Distance 및 LIS 기반 Linear Conflict, Additive PDB, 여러 분할 및 대각선 대칭 휴리스틱의 최댓값을 활용합니다.
- 125bit 보드 인코딩, 해시 기반 중복 상태 검출, 더 낮은 g값 발견 시 노드 재개방을 지원합니다.
- Anytime Weighted A*는 가중치를 4, 2.5, 1.7, 1.3, 1.1, 1 순서로 줄입니다. 기본값은 단계별 재시작입니다. `--reuse`는 OPEN과 best-g를 유지하면서 가중치 큐를 재구성합니다. 레코드 한도에 도달하면 현재 최선의 해와 하한을 유지한 채 다음 가중치에서 재시작합니다.
- 가중치가 없는 f값 우선순위 큐를 별도로 유지하여 최적해의 하한을 계산하고, 허용적 휴리스틱을 통해 현재 최선의 해보다 개선될 가능성이 없는 경로를 가지치기합니다.
- `--weight 1`: A*를 실행합니다. `--ida`: 메모리 제한형 IDA*를 실행하며, 가중치를 지정하면 Weighted IDA*로 동작합니다.
- `--weight 2 --first`: 첫 번째 해를 찾는 단일 탐색 패스를 실행합니다.
- `--focal K`: 조건을 만족하는 낮은 f값의 후보 노드 중 최대 K개를 대상으로 선택합니다. `--model PATH`를 지정하면 학습된 점수를 이용해 후보 순서를 정할 수 있습니다. 논문의 K-Focal Search를 완전히 재현한 것이 아니며 GPU 배치 추론도 구현되지 않았습니다.
- 제한 시간이나 노드 수 안에 해를 찾지 못할 수 있습니다. `optimal=1`은 이 구현에서 최적성이 증명되었음을 뜻합니다. 독립 역방향 BFS로 생성한 최적 거리 데이터는 validate 명령으로 검증합니다.
- PDB 생성기는 비용이 0인 빈칸 이동의 연결 영역을 통합하고, 빈칸 위치별 최소 비용을 부분 순열 Ranking으로 저장합니다.
- 압축기는 원본 거리값 및 정확한 MD 차분 `(PDB-MD)/2`에 대해 Byte, 최소 비트 폭 패킹, Bit Plane 등을 적용하고 Gzip 압축 결과가 가장 작은 형식을 선택합니다. 거리값은 손실 없이 복원됩니다. XZ/Zstd 및 1bit Zero-Aware PDB는 아직 구현되지 않았습니다.

## 학습 기반 휴리스틱 (실험적)

```sh
./build/puzzle24 dataset --count 1000 --steps 30 --seconds 1 --nodes 100000 > train.csv
python tools/train.py train.csv model.txt
./build/puzzle24 bench --pdb 55554 --focal 16 --model model.txt --weight 1.2 --count 3 --steps 40
```

학습 데이터는 최적성이 증명된 경로만 사용합니다. 최적 경로의 각 접미 경로 역시 최적입니다.

얕은 CPU MLP는 타일의 목표 위치 대비 변위를 특징으로 사용합니다. 허용적 휴리스틱은 아니므로 탐색 순서를 결정하는 용도로만 사용합니다. 초기 학습 실험에서는 동일 분포의 검증 데이터에서 MAE 3.57회를 기록했습니다. 이는 완전 무작위 보드에서의 검증 결과가 아닙니다.

학습된 모델은 포함되어 있지 않으며 스크립트로 직접 학습해야 합니다. DeepCubeA 방식의 대규모 가치 신경망과 GPU 배치 추론 기반 탐색은 아직 완성되지 않았습니다.

## 적응형 가중치 제어

`--adaptive`는 가중치 2.2에서 시작합니다. 최초 해를 찾지 못한 상태에서 탐색이 정체되면 가중치를 높입니다. 해를 찾은 뒤에는 현재 해 길이 U, 최적해 하한 L, 경과 시간 비율로 목표 가중치를 계산하고 이전 값과 가중평균하여 부드럽게 변경합니다. 가능한 경우 OPEN과 best-g를 유지하며, 레코드 한도 도달 시 U와 L을 보존하고 다른 가중치에서 재시작합니다. 고정된 6회 탐색이 아니라 시간 제한이나 최적성 증명까지 탐색합니다. 알려진 최적해는 솔버에 전달하지 않습니다.

## 추가 탐색 최적화 옵션

| 옵션 | 기능 |
| --- | --- |
| `--compact` | Open Addressing 기반 best-g 인덱스, 상태 키 중복 저장 제거 |
| `--packed-pdb` | 3bit MD 차분 직접 조회, 표현 범위 초과 그룹은 원본 Byte 방식 사용 |
| `--refine` | 탐색 예산의 최대 15%를 경로 구간 단축에 배정 |
| `--opportunistic-refine` | 새 해가 발견될 때 최대 35ms 동안 경로를 단축하고 전체 탐색 재개 |

Compact 및 경로 개선 옵션에는 `--adaptive`가 필요합니다. 3bit PDB 옵션은 다른 탐색 방식에서도 사용할 수 있습니다. 모두 선택 옵션입니다.

```sh
./build/puzzle24 bench --pdb 6666 --corpus benchmarks/korf50.txt --count 50 --seconds 10 --nodes 3000000 --adaptive --compact --packed-pdb
```

## 정확성 검증 및 비교 실험

```sh
./build/puzzle24 validate --pdb 444444,55554 --steps 14 --count 4
./build/puzzle24 heuristic-bench --pdb 6666 --count 1000000
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --restart
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --reuse
```

독립 BFS 검증기는 휴리스틱의 허용성, 증분 갱신, 표본 입력에 대한 A*, IDA*, 재사용 탐색의 최적 거리를 검증합니다. 6666 CI는 깊이 12까지 42,272개 상태와 141,084개 이동을 검증했습니다. 기존 깊이 14 로컬 검증 범위는 218,893개 상태와 728,278개 이동입니다. 재사용 탐색은 444444와 55554를 함께 사용한 깊이 12 로컬 검증을 통과했습니다.

증분 평가는 변경된 행·열과 PDB 그룹만 갱신합니다. 전체 재계산은 `--full-heuristic`으로 비교할 수 있습니다.

[이전 벤치마크](benchmarks/summary.csv) · [개발 로드맵](ROADMAP.md)
