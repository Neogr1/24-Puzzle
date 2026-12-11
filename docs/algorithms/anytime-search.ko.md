# A*, IDA*, Anytime Weighted A*와 Warm2

[알고리즘 목차](README.md) | [공통 휴리스틱](heuristics.ko.md)

## 1. A* 기본 구조

OPEN은 아직 확장하지 않은 상태, best-g는 각 정확한 상태 키에 대해 현재까지 가장 작은 g를 기록한다. CLOSED는 확장한 상태이다. 기본 우선순위 f=g+h, 동률이면 작은 h를 우선한다. 부모 레코드 ID와 이동 방향으로 해를 복원한다.

```text
insert(start,g=0,h(start))
while OPEN not empty and budget remains:
  pop best priority; ignore stale record
  if g+h >= incumbent_length: discard
  if goal: update incumbent
  for legal move (except immediate inverse):
    if same state has <= new_g: skip
    compute admissible child_h
    if new_g+child_h >= incumbent_length: skip
    create record; reopen on lower g; push OPEN
```

A*의 목적은 최소 비용 경로이다. 시간/레코드 제한에서는 미해결 또는 증명되지 않은 해로 끝날 수 있다. 더 낮은 g가 발견되면 기존 경로를 대체하고 재개방한다. 부모 경로 레코드는 불변으로 유지해 이전 경로의 복원이 깨지지 않게 한다.

## 2. Weighted A* 및 Anytime

f_w=g+w*h, w≥1. w가 크면 목표에 가까운 노드를 빠르게 찾는 경향이 있고 w=1이면 A* 순서이다. 예를 들어 A:(g=25,h=40), B:(g=15,h=48)은 f=65,63으로 B 우선이지만 w=2이면 f_w=105,111로 A 우선이다. 가중 점수는 탐색 순서일 뿐 가지치기의 하한이 아니다.

기본 Anytime은 4→2.5→1.7→1.3→1.1→1의 가중치 단계로 탐색한다. 기본은 단계별 재시작; --reuse는 OPEN/best-g를 유지하고 우선순위만 재계산한다. 기존 해 U와 증명된 L은 보존한다. 레코드 한도나 시간이 부족하면 종료/재시작할 수 있다.

최적성 증명은 별도의 비가중 하한을 사용한다. 살아 있는 frontier의 min(g+h)로 L을 갱신한다. 유효한 해 U와 L이 같으면 최적성 증명이다. 중간에 무효 후보를 제거하더라도 살아 있는 개선 frontier를 잃지 않아야 한다. 단순히 가중 탐색 점수가 U 이상이라고 증명할 수는 없다.

## 3. IDA*

IDA*는 깊이 우선으로 f 한도 B를 넘는 노드를 제거한다. 초기 B=f(root), 반복이 실패하면 이번에 초과한 f 중 최소값으로 B를 올린다. 동일한 보드를 제자리 swap/backtrack하고 즉시 역이동을 생략한다. 매 반복마다 best-g TT를 새로 만든다. TT 크기는 레코드 제한까지이며 더 낮은 g는 갱신한다.

```text
B = floor(w*h(root))
repeat:
  next = infinity
  DFS(s,g):
    f=g+floor(w*h(s))
    if f>B: next=min(next,f); return failure
    if goal: return path
    check per-iteration best-g TT
    recursively try legal noninverse moves; undo each move
  if found or deadline: stop
  B=next
```

w=1이면 허용적 하한을 바탕으로 최적성을 증명할 수 있다. Weighted IDA*는 더 공격적인 제한으로 해를 빠르게 찾는 실험적 방법이며 w>1일 때 자동 최적 판정하지 않는다. A*보다 frontier 메모리는 작지만 반복 방문이 많아질 수 있다.

## 4. Adaptive Weighted A* 실제 제어식

구현 [search.hpp](../../src/search.hpp)는 시작 weight=2.2, 첫 해 전 정체 2개 interval 또는 cap 도달 시 +0.3(최대4.0)으로 조정한다. 최초 해 이후에는 인증된 gap=U/max(1,L)-1, t=elapsed/budget를 이용한다.

target = clamp(1.05 + 1.7*gap*(1-0.55*t), 1.05, 2.5).

단일 adaptive 모드에서는 개선 또는 정체/충분한 차이가 있으면 weight=clamp(0.45*weight+0.55*target,1,4). 시간에 따라 gap이 줄고 w가 감소하도록 설계되었다. known optimum은 사용하지 않는다.

제어 interval은 남은 시간과 clamp(budget*(해 발견 전 0.08, 이후 0.13),0.08,1.5)의 작은 값이다. 각 interval마다 frontier를 이어서 탐색하며 상태를 갱신한다.

### 4.1 Adaptive Portfolio

6개 가중치 bias arm: 0, -0.16, +0.18, -0.32, +0.36, +0.55.
aim=clamp(target+bias[arm]*(1-0.4*t),1.02,2.8).
보상은 최초 해 2점, 이후 개선 이동 수, +0.25*하한 증가량이다. interval마다 arm의 시도와 누적 보상을 기록한다. restart 등 arm 전환 조건에 도달하면 아직 시도하지 않은 arm을 우선하고, 이후 평균 보상 + sqrt(2*ln(total_trials+1)/trials)로 선택한다. 현재 arm을 제외한다. 성공적 reclaim 시 전환은 별도 opt-in --reclaim-reweight가 있어야 한다. 보상은 시간 단위가 아닌 interval 단위이므로 정규화된 확률 추정 또는 최적 bandit이라는 보장은 없다.

소스: [portfolio_arm.hpp](../../src/portfolio_arm.hpp), [search.hpp](../../src/search.hpp).

## 5. Grouped OPEN, Packed Records, Dense Index

Grouped OPEN: 같은 (g,h)의 모든 노드는 같은 가중 점수를 갖는다. 노드마다 heap entry를 만들지 않고 (g,h) bucket마다 하나만 유지하고 내부 ID는 LIFO. w 변경 시 bucket 수 B만큼 우선순위를 다시 계산하여 heapify한다. 기존 노드 N개를 모두 재정렬하는 O(N) 대신 bucket 수에 비례한다(B≤N). 하한용 bucket은 비가중 g+h를 별도로 추적한다.

Packed Records: 일반 레코드 32바이트를 24바이트로 줄인다(코드 static_assert). 125비트 상태, 부모 ID, 깊이/휴리스틱/이동 및 플래그를 packed 표현으로 관리한다. 레코드 수 3,200만개라면 순수 레코드 최대 크기 약 768MB(십진), 해시/PDB/OPEN 등의 추가 메모리는 별도이다.

Dense index(--packed-index 2): exact-key best-g용 open addressing 인덱스의 슬롯과 주소 변환을 최적화한다. 전체 보드 Key 비교는 유지되므로 fingerprint collision만으로 상태를 동일하다고 보지 않는다. --reserve-records는 메모리 확장/재할당을 줄인다. 상태 갱신 --fast-state는 움직인 두 타일의 packed 필드를 XOR로 변경한다.

코드: [anytime.hpp](../../src/anytime.hpp), [grouped_open.hpp](../../src/grouped_open.hpp).

### 5.1 Ranked Reclaim

레코드 cap에 도달하면 처음부터 다시 탐색하는 대신 개선 가능 frontier를 보존한 채 기록을 회수한다.

```text
mark every live OPEN node with g+h<U
reverse scan immutable parents: mark all ancestors of marked nodes
if free fraction < configured threshold: do not reclaim
build rank/select mapping for kept old IDs
compact records in old ID order; remap parents
rebuild exact-key index, grouped OPEN and lower buckets
resume using same incumbent and certified lower
```

RankKeep는 keep bitset과 prefix popcount로 old ID를 새 ID에 매핑한다. 32M개 old→new uint32_t 배열은 128MB이지만 bitset+rank metadata의 합성 실험은 약6MB였다(전체 RSS가 6MB라는 뜻이 아님). Single20의 single-pass rebuild는 retained records를 한 번 순회하며 index와 live OPEN을 함께 재구성한다. 이전 방식은 두 단계였다. 제거된 CLOSED는 이후 재확장될 수 있지만 개선 가능한 frontier와 부모 경로는 유지한다.

20%는 회수할 최소 비율이다. 실제 코드는 incumbent가 있고 cap에 도달했으며 남은 탐색 시간 3초 초과일 때 ranked reclaim을 시도한다. 회수할 공간이 부족하거나 시간 제약에 걸리면 재시작할 수 있다. 원자적 재구축은 엄격한 실시간 제한을 보장하지 않는다.

## 6. Warm2 정확한 구성

Warm2는 별개의 휴리스틱이 아니라 위 구조와 초기 개선 정책을 묶은 프리셋이다.

| 구성 | 값 |
| --- | --- |
| PDB | 6666 Component Zero + Lazy + transpose |
| 검색 | Adaptive Portfolio + compact |
| OPEN | Grouped OPEN + lower buckets |
| 레코드 | 32M, packed, reserved |
| 인덱스 | dense mode 2 |
| 회수 | ranked20 + single pass |
| 초기 | 기본 adaptive weight 2.2 |
| 첫 해 이후 | 탐색 시작 기준 2초 전까지 실제 priority weight 1.4 |
| 그 이후 | 계속 갱신해 온 adaptive 정책 복귀 |

첫 해를 찾은 시점부터 추가 2초가 아니다. 전체 탐색 시간의 첫 2초 내에서 incumbent가 있을 때만 적용된다. 최초 해 발견이 2초 이후라면 고정 구간은 없다. --post-weight-until은 전체 시간보다 작아야 하므로 웹에서 Warm2는 >2초가 필요하다. 비가중 하한, 증명 조건, incumbent pruning은 동일하다.

Packed32: packed 기록 + 기존 인덱스. Dense32: index mode2 추가. Reclaim20: dense+두 단계 회수. Single20: 단일 패스 회수. Warm2: Single20+고정 가중치 창.

정확한 재현 명령: [README](../../README.ko.md). 5초 공개496 기준 360/496 exact, mean extra0.673387. 해당 값은 과거 run48675613849의 측정치이며 다른 CPU/입력의 보장값이 아니다. [결과 CSV](../../benchmarks/warm2_full_5s_summary.csv).

## 7. 기타 탐색 옵션과 한계

- Focal: 낮은 f의 적격 후보 중 최대 K개를 살펴보고 모델/휴리스틱 점수로 순서를 선택한다. 논문 K-Focal의 완전 재현이나 GPU 배치 추론이 아니다.
- Perimeter: 목표 주변에 미리 역방향 BFS 경로를 만들고 만나면 suffix를 연결한다.
- Stitch/Refine: 이미 찾은 경로나 탐색 기록에서 더 짧은 연결 경로를 찾는다. 경로 자체는 반드시 재생 검증한다.
- Bounded polish: 허용적 하한의 목표 길이 이하 탐색을 완료한 경우에만 최적성 하한을 올릴 수 있다.

자세한 성능 및 채택 여부는 [탐색 연구 기록](../experiments/search.ko.md) 참조. 결과의 exact는 참조 최적 길이와 일치한다는 의미이고 optimal/certified는 솔버 자체 증명이라는 별개 개념이다.
