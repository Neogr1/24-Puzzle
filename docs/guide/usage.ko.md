# 실행 가이드

[문서 목차](../README.md) | [English](usage.en.md)

## 웹 실행 환경

Windows, macOS, Linux에서 Docker 및 Compose로 로컬 웹 UI를 실행합니다.

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

[http://localhost:8080](http://localhost:8080)에 접속합니다. Docker는 실행 파일 3개와 학습 가중치를 포함합니다. Early 33이 5초 제한으로 자동 선택됩니다. **PDB 준비** 버튼을 누르면 누락된 그룹을 생성하며, 즉시 실행하려면 빠른 시작을 선택합니다. 생성 데이터는 Docker 볼륨에 저장합니다. 6타일 Zero-Aware 생성은 메모리 사용량이 크므로 대형 구성에는 Docker 메모리 8GB 이상을 권장합니다. 최초 PDB 생성 및 로딩 시간은 탐색 시간과 별개입니다. `docker compose down`으로 종료하면 볼륨은 유지됩니다.

## 기존 Docker 웹 업데이트

프로젝트 폴더에서 아래 명령을 순서대로 실행합니다. 기존 Compose 프로젝트와 볼륨 이름을 유지하세요. 로컬 변경으로 업데이트가 중단되면 변경 내용을 확인하고 보존하세요.

~~~powershell
git switch main
git pull --ff-only
docker compose up -d --build
docker compose ps
(Invoke-RestMethod http://localhost:8080/api/config).recommended
~~~

1. 화면의 **솔버 설정**에서 Early 33이 보이는지 확인합니다. API에서는 profile이 relative, strategy가 early33, seconds가 5, nodes가 0입니다. 0은 탐색 폭을 자동으로 정한다는 뜻입니다.
2. **PDB 준비**를 누릅니다. PDB는 퍼즐 일부를 목표 위치에 옮기는 데 필요한 이동 수를 미리 저장한 표입니다. 기존 6666 Zero-Aware 네 그룹이 있으면 빈칸 보정표 여섯 개만 생성합니다. 처음부터 만들면 열 그룹입니다. 로컬 실측 파일 합계는 약 1.95 GB이고 이 중 추가 보정표는 약 1.17 GB입니다. 시간은 CPU와 디스크에 따라 달라집니다. 볼륨까지 지우는 `docker compose down -v`는 피하세요.
3. 첫 풀이에서 표를 RAM으로 읽습니다. 이후 같은 모델의 풀이에서는 기본 10분간 재사용합니다. Warm2로 전환해 풀면 공용 파일은 유지되고 메모리의 표는 교체됩니다. 표가 준비되기 전에는 **모델 변경 → 빠른 시작**으로 작은 문제를 풀 수 있습니다.
4. 10초나 30초로 바꾸려면 **모델 변경**에서 해당 시간을 지원하는 다른 모델을 선택합니다. 33번은 실험에서 검증한 5초만 지원합니다. 공개 496개, Korf 50개는 개발 자료입니다. [처음 보는 문제에서의 성적](../research/early33.ko.md)을 함께 확인하세요.

### 웹 API로 확인하기

웹 직접 입력은 기본적으로 0이 빈칸이고 1~24가 타일입니다. HTTP API에서는 24가 빈칸이고 0~23이 타일입니다. 다음 예시는 한 번 오른쪽으로 이동하면 끝나는 보드입니다. PDB 준비를 마친 뒤 실행하세요.

~~~powershell
$body = @{ board = @(0..22) + @(24,23); profile = 'relative'; strategy = 'early33'; seconds = 5; nodes = 0 } | ConvertTo-Json
Invoke-RestMethod -Method Post -Uri http://localhost:8080/api/solve -ContentType 'application/json' -Body $body
~~~

응답의 path는 R, length는 1입니다. seconds는 탐색 시간이고 wall_seconds는 로딩을 포함한 서버 처리 시간입니다. 같은 요청을 반복하면 캐시가 켜진 상태에서 pdb_cache_hit이 true가 됩니다. Linux 네이티브 빌드에서는 puzzle24와 같은 디렉터리에 puzzle24_relative를 둡니다. Windows에서는 Docker Desktop을 사용하세요. Windows 네이티브 빌드에는 33번이 포함되지 않습니다.

Docker 없이도 아래 빌드를 수행한 후 `python web/server.py --solver build/puzzle24`로 실행할 수 있습니다(Windows 다중 구성 빌드: `python web/server.py --solver build/Release/puzzle24.exe`). Python 3.10 이상 표준 라이브러리만 사용합니다. 누락된 PDB는 웹 UI에서 생성할 수 있습니다.

1~24 타일과 0 빈칸 또는 CLI 형식 입력, 무작위 보드, 타일 직접 이동, Korf50 / DeepCubeA100 입력, 탐색 옵션, 풀이 애니메이션 및 실행별 비교를 지원합니다. PDB는 첫 요청에서 메모리에 올려 재사용하며 PDB 로딩 및 프로세스 시작 시간은 전체 실행 시간으로 별도 표시합니다. 네이티브 서버는 기본적으로 localhost에 바인딩되며 Docker Compose는 모든 IPv4 인터페이스에 포트를 공개합니다. 학습 가중치는 로컬 파일에서 읽으며 GPU나 외부 서비스가 필요하지 않습니다.

### 실시간 진행 상태 및 풀이 재생

웹 러너는 실제 PDB 생성 BFS 계층, 그룹 완료 수, 파일 로딩, 런타임 인덱스 구축, 탐색 시간 예산, 확장 노드, 현재 최선 해 및 증명된 하한을 표시합니다. 순열 확보율은 Zero-Aware 전체 구축 완료율이 아닙니다. 로딩·탐색·검증 시간을 구분하며, 풀이 경로는 다섯 이동씩 표시하고 각 이동을 클릭하여 해당 단계로 이동할 수 있습니다. 원본 복원은 경로를 삭제하지 않습니다. 네이티브 `--progress` 옵션은 stderr에만 진행 정보를 기록하므로 stdout 결과 형식은 그대로입니다.

풀이 경로 옆 **풀이 복사** 버튼으로 전체 경로를 `16-RULDL LLDDR RRDUU R` 형식(실제 이동 횟수, 하이픈, 빈칸 이동 방향 5개씩)으로 복사할 수 있습니다. 재생 위치와 무관하게 전체 풀이를 복사합니다. LAN HTTP에서는 대체 복사 방식을 사용하고, 브라우저가 차단하면 직접 복사할 텍스트를 표시·선택합니다. 새 보드 또는 재탐색 시 이전 복사 결과를 초기화합니다.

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

## 추천 Zero-Aware PDB

4개 그룹을 직접 생성(시간·메모리 필요)하거나 [실험 #47648344624](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624)의 Zero-Aware Artifact 4개를 내려받아 기본 PDB 및 `.zero.gz` 파일을 `db/6666/`에 배치합니다. 두 파일 종류 모두 필요합니다.

```sh
./build/puzzle24 generate --pdb 6666 --zero-aware --compact-generate
./build/puzzle24 verify --pdb 6666 --zero-aware --zero-direct --packed-pdb
```

## 연구용 CLI와 Docker 범위 (2026-12-11)

웹 API는 Packed Component Zero에서 레코드 1,000~3,200만개, 기존 모델에서 최대800만개, Beam은 0(폭 자동)을 허용합니다. Early 33은 5초로 고정하며 나머지는 0.1~120초입니다. Warm2는 2초를 초과해야 합니다. Docker는 세 네이티브 실행 파일과 최신 요약 CSV 및 코퍼스를 포함합니다. 6666 Zero-Aware 파일이 없으면 PDB 준비를 선택합니다. Component 조회는 `--component-zero --zero-aware --packed-pdb`를 사용하며 `--zero-direct`와 함께 쓰지 않습니다. Beam은 실험 후보이며 미병합 ID/prefix 실험은 아직 웹에서 실행하지 않습니다. 업데이트 시 Named Volume을 보존합니다. CPU 전용입니다.

배포용 빌드는 BUILD_TESTING=OFF로 실행 파일 세 개만 컴파일하고 PDB를 생성하지 않습니다. 기본 네이티브/CI 빌드는 전체 테스트와 연구 도구를 유지합니다. 기존 Named Volume은 그대로 사용합니다. 새 볼륨에서는 빠른 시작이 Linear Conflict로 동작합니다. UI만 변경하면 C++ 빌드 레이어 캐시를 재사용합니다(--no-cache 불필요). CPU/RAM 여유가 있으면 `docker compose build --build-arg BUILD_JOBS=4`로 병렬 컴파일 수를 조절할 수 있습니다. 웹 컨테이너와 HTTP API는 `web-modern-smoke.yml`에서 별도 통합 검증합니다. Compose의 LAN 공개 설정은 의도된 것으로 인증 없는 공개 인터넷 서비스로 사용하지 않습니다.

## 모델 선택 및 풀이 재생

솔버 설정의 **모델 변경**을 누릅니다. 동일 실행 구성은 하나의 항목으로 묶이며 반복 실험으로 중복 모델을 만들지 않습니다. 비교 문제 세트와 5/10/30초 탐색 제한을 선택하고 성능 정렬 후 모델을 선택하면 실제 솔버에도 해당 시간이 적용됩니다. 동일 조건에서 측정하지 않은 지표는 미측정으로 표시합니다. 최적해 미확인 문제는 평균 해 길이와 해결률만 표시하며 오차율·최적해 일치율을 표시하지 않습니다. 이전 비교용 구성은 체크박스로 펼칠 수 있고 연구 후보/실험 모델은 기본 추천과 구분합니다. 빠른 시작은 준비된 소형 PDB 또는 Linear Conflict를 사용합니다. 선택된 모델의 출처와 지표는 솔버 설정 카드에서 확인합니다. 탐색 시간은 기본 화면에서 변경하고 직접 구성은 고급 설정을 사용합니다. 별도 모델 벤치마크 영역은 제거했으며 세션 실행 비교 기록은 유지합니다.

직접 보드 입력을 접을 수 있고 30/80/160수 스크램블 선택을 제공합니다. 풀이 재생은 속도 선택, 이전/다음 버튼, 입력 컨트롤 밖의 좌우 방향키를 지원합니다. 전체 풀이 복사 형식은 유지합니다.

Rank v2는 공개496/5초 평가를 마친 저메모리 후보로 모델 선택 창에 포함됩니다. Warm2는 33번 실행 파일이 없는 환경의 기본 모델입니다. [동일 실행 비교](../../benchmarks/beam_rank_v2_full_5s_summary.csv). 외부 호스팅은 자동 생성하지 않으며 기존 PC의 Docker/LAN 접속으로 사용 가능합니다.

## PDB 메모리 재사용

웹은 PDB를 사용하는 첫 요청에서 네이티브 솔버의 resident 프로세스를 시작합니다. 압축 해제된 거리 테이블 및 조회 인덱스만 다음 요청에 재사용하고, OPEN/CLOSED, 노드, 이전 풀이 경로와 시간/가중치 설정은 유지하지 않습니다. Warm2, Dense/Reclaim 계열, Rank v2/Beam은 Component Zero 프로필이 같으면 같은 프로세스와 PDB를 재사용합니다. 다른 PDB 프로필 선택 후 풀이하면 기존 프로세스를 종료하고 새 프로필만 로딩합니다. Linear Conflict 풀이는 별도 실행되어 기존 PDB 캐시를 바꾸지 않으며 캐시 만료 시간도 연장하지 않습니다.

기본 유휴 시간은 마지막 PDB 풀이 종료 후 600초입니다. 다시 풀 때마다 갱신되며 탐색 중 만료되지 않습니다. 화면에서 남은 유지 시간과 메모리 해제 버튼을 확인할 수 있습니다. PDB를 새로 생성할 경우, 오류/타임아웃이 발생할 경우, 서버 종료 시 캐시 프로세스를 정리합니다. 디스크 PDB는 삭제되지 않습니다. Linux/glibc에서는 탐색 종료 후 malloc_trim으로 반환 가능한 임시 메모리를 OS에 반환합니다. 실제 RSS는 allocator와 PDB 형식에 따라 달라집니다.

Docker Compose의 프로젝트 루트 .env에서 `PDB_CACHE_SECONDS=1800`처럼 설정하면 30분으로 변경됩니다. 0은 비활성화, 최대 86400초입니다. 설정 변경 후 `docker compose up -d`로 컨테이너를 갱신합니다. 직접 실행은 `--pdb-cache-seconds 600` 옵션을 사용합니다. 최초 로딩 시간은 그대로이며 이후 동일 프로필 요청은 PDB 디코딩/인덱스 구축 시간을 절약합니다. 검색 시간 제한은 변하지 않습니다.

## 서버 변경 후 검증

2026년 12월 23일 Linux 환경에서 HTTP API로 두 번 검증했습니다. AMD EPYC 9V74, GCC 14.2로 빌드하고 거리표 파일 열 그룹을 준비한 상태에서 각 회차의 메모리 캐시를 비웠습니다. 첫 요청은 1수 문제였고 전체 응답은 73.59초와 65.38초였습니다. 두 번째 요청인 공개 143번은 두 회차 모두 캐시를 재사용해 약 4.90초에 97수 경로를 반환했습니다. 마지막으로 완성된 보드의 0수 응답과 캐시 해제를 확인했습니다. 두 회차는 속도 보장 수치가 아닙니다.

서버가 8080 포트에서 실행 중이고 거리표 열 그룹이 준비된 환경에서 아래 명령으로 재검증할 수 있습니다. 검사 과정에서 서버의 메모리 캐시가 비워집니다. 디스크 파일은 유지됩니다.

~~~sh
python3 web/relative_smoke.py
python3 web/smoke.py
~~~

첫 명령은 33번 모델의 입력 거부, 경로 재생, 하한, 캐시를 확인합니다. 두 번째 명령은 이전 모델과 LAN 요청 처리를 확인합니다. 추가로 12번 빈칸 보정표를 웹 실행 파일로 다시 생성해 연구용 원본과 비교했습니다. 거리표와 압축 보정 파일 모두 바이트 단위로 일치했습니다.
