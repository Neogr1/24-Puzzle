# Weighted Inversion Distance와 Adaptive Prefix Portfolio

[알고리즘 목차](README.md) | [Layer Beam](beam-search.ko.md)

이 문서는 사용자 제공 역사적 C 솔버에서 영감을 얻은 연구용 알고리즘의 실제 구현을 설명한다. 사용자 원본과 역사 보드는 공개 저장소에 포함하지 않는다. Gate 및 Prefix 실험은 현재 웹의 기본 Warm2/Rank-Tie와 별도이다.

## 1. Inversion Distance

빈칸을 제외한 row-major 타일 순서의 inversion count I_r와, 보드 위치와 타일 ID를 주대각선 변환한 순서의 I_c를 계산한다. 역전은 앞에 있는 타일의 목표 ID가 뒤 타일의 ID보다 큰 쌍이다.

5×5에서 타일이 세로로 이동하면 row-major 순서의 실제 타일 네 개를 지나므로 I_r 변화는 -4,-2,0,2,4 중 하나이다. 가로 이동은 I_r을 바꾸지 않는다. transpose 순서에서는 역할이 반대이다. 해결 가능한 보드에서는 양쪽 역전 수가 짝수이다.

ID(s)=ceil(I_r/4)+ceil(I_c/4).

각 축에서 필요한 최소 이동 수를 합한 허용적 하한이다. 두 축의 이동 비용은 서로 겹치지 않는다. 원본의 정수식 I/4+(I%4)/2는 짝수 I에서 ceil(I/4)와 같다.

증분 업데이트: 이동 타일이 순서상 가로지르는 4개 타일 중 작은 ID의 개수를 less라 하면, 높은 순서 위치에서 낮은 위치로 이동할 때 delta=2*less-4, 반대는 부호 반전이다. 이동 축에 맞는 inversion count만 변경한다. 초기 count는 seen bitmask와 popcount로 계산한다. 해당 구현은 [inversion_pair.hpp 연구 브랜치](https://github.com/Neogr1/24-Puzzle/blob/research/beam-inversion-gate/src/inversion_pair.hpp)에 있다.

## 2. 원본 가중 가지치기의 의미

L=MAXLEN, g=현재까지 이동 수, X=가중치, CUT=가중 ID를 해제할 남은 이동 수이다.

```text
if MD > L-g: prune (허용적)
if L-g > CUT and X*ID > L-g: prune (X>1이면 추정 기반)
otherwise: expand
```

남은 예산이 많은 초중반에는 가능성이 낮아 보이는 경로를 제외하고 마지막 CUT수에서는 원래 MD 탐색으로 복귀한다. Weighted A*가 OPEN 우선순위를 바꾸는 것과 달리 가중 ID는 경로를 직접 제거한다. 따라서 실패했다고 목표 길이 이하의 해가 없다고 결론 낼 수 없다.

사용자 과거 기록의 설정 24개에 대한 1 CPU초 로컬 실험은 수동 X/CUT 12/24, 고정 X1.45/CUT30 2/24, MD 단독 및 비가중 ID 각각 0/24 해결. 각 보드에 원래 기록된 L을 제공한 회고적 실험이므로 일반화 또는 최신 PDB와의 우위를 입증하지 않는다. 알려진 최적 길이로 사용할 수 없는 과거 기록도 있다. [원본 재현 연구](../research/inversion-gate.md).

## 3. Rank-Tie에 Weighted ID Gate 이식

최초 해를 찾은 뒤 U-2를 목표 길이 L로 지정한다. 퍼즐의 모든 해 길이는 같은 parity를 가지므로 짧은 해의 길이는 적어도 2수 줄어든다.

IDFixed: X=1.45, CUT=30.
IDAdaptive: X100=clamp(floor(100*(L-2)/max(1,ID(root))),100,202), X=X100/100.

각 gated pass에서 L을 고정하고 child depth g에 대해 L-g>30일 때 X*ID(child)>L-g이면 PDB 조회 전에 제거한다. 단, same-layer 중복 검사 후 적용한다. 최초 해 전에는 gate를 쓰지 않고 incumbent 이후에는 짝수 pass에서만 gate를 적용하여 ungated pass도 유지한다. 6666 PDB와 learned tie score, 기존 U 및 L 인증은 그대로 유지한다. ID gate 제거 수와 admissible g+h pruning은 별도로 계측한다.

실험 결과 run48785495803: Korf50 Warm2/RankTie/Fixed/Adaptive 평균 초과 2.08/1.88/1.88/1.88, 최대 6/4/6/4. 단순 X 자동 계산만으로는 Rank-Tie보다 의미 있는 해 품질 개선을 확인하지 못했다.

## 4. Adaptive Prefix Portfolio의 핵심 구조

200813 사례는 최초 상태에서 특정 첫 이동을 한 후의 하위 문제를 별도로 탐색하는 발상이다. 해당 기록의 고정된 L 이동 후 107수는 원래 상태에서 prefix를 포함하여 108수에 해당한다. 이를 모든 가능한 첫 이동에 일반화한다. 현재 구현은 깊이 1까지 분리하며 깊이 2~8 추출은 향후 후보이다.

Root arm: 원래 보드, width8192, gate 없음.
Prefix arms: 원래 보드의 합법적인 L/R/U/D 각각에 대해 이동 후 상태, width2048, gate 가능. 마지막 prefix 이동의 즉시 역이동을 제외한다.

각 arm은 독립적으로 보유한다:
- root state와 prefix 경로, root_h
- immutable parent 기록과 현재 frontier/레이어 depth
- X100, CUT, target limit, epoch, 방문 레이어 수
- best minimum h 및 quality 점수, salt

최초 350ms 내에 Rank-Tie Beam을 실행하여 유효한 incumbent를 찾으려고 시도한다. 이 시간도 전체 5초 예산의 일부이다. 이미 최적이 증명되면 끝낸다. 해를 못 찾은 경우에는 arm에서 처음부터 해를 찾는다. 초기 cap 180(전체 길이). 이후 incumbent 길이 U가 있으면 global target U-2를 사용한다.

각 하위 문제의 depth g_local과 prefix 길이 p를 더해 global g=p+g_local을 계산한다. 예: U=108, p=1이면 L=106, 하위 문제에서 남은 전체 목표는 105수이다. PDB 및 weighted ID는 하위 보드의 현재 상태에 대해 평가하되 길이 제한에 prefix 비용을 포함한다.

## 5. 탐색 유지와 스케줄러

```text
seed incumbent (350 ms)
initialize root arm and legal first-move arms
until global deadline or U == certified root lower:
  skip arms whose prefix length + root_h >= U
  select feasible arm by scheduler
  if its previous pass ended: reset that arm only
  expand exactly one beam layer using current X, CUT, target
  retain selected frontier and parent records
  if complete solution: prepend prefix, replay, update global U
  update statistics and arm score
```

한 레이어가 완료된 후 다른 arm으로 바꿔도 frontier와 부모 기록은 유지된다. 패스가 끝나면 해당 arm만 재시작하고 salt를 변경한다. deadline에 의해 레이어 중간에서 종료하는 것은 전체 탐색 종료이며, arbitrary instruction 수준의 중단/재개는 구현하지 않는다.

Fixed: feasible arm들을 회전 순서로 선택하고 고정 X=1.45/CUT=30을 사용.
Adaptive: 아래 priority로 선택한다.

progress=(root_h-min_h_seen)/max(1,root_h).
slack=(L-(global_next_depth+layer_min_h))/max(1,L).
quality=0.65*progress+0.35*clamp(slack,-1,1).
priority=quality+0.32*sqrt(log(total_turns+2)/(visits+1)).

방문이 적은 arm에도 탐색 기회를 주는 UCB 형태의 보너스이다. 개선 해를 얻으면 quality=1.5, 후보가 없어 패스 종료 시 quality를 절반으로 낮춘다. Adaptive에서는 다섯 번째 turn마다 feasible root arm을 우선하여 전체 탐색 경로도 남긴다. 한 레이어의 비용은 폭에 따라 다르므로 동일 turn 수가 동일 시간 예산이라는 뜻은 아니다. 현재 priority는 실제 per-second reward가 아닌 heuristic score이며 향후 계측/개선 대상이다.

## 6. 온라인 X, CUT, MAXLEN 제어

초기 X는 prefix arm이 depth0일 때 현재 목표와 해당 root ID를 이용하여 계산한다. X100=clamp(floor(100*(L-p-2)/max(1,ID(root))),100,202). Prefix arm에서만 gate를 쓰며 incumbent가 존재하고 L-g_child>CUT일 때 검사한다.

각 완료 레이어에서 ID 검사 수와 제거 수로 rejection ratio를 계산한다.

| 조건 | 변경 |
| --- | --- |
| 제거율 >65% 또는 남은 후보 <width/8 | X100 -=3, CUT +=2 |
| 제거율 <15% 및 후보 >width | X100 +=2, CUT -=1 |
| 나머지 | 유지 |

X100은 100~202, CUT은 20~45로 제한한다. X를 낮추면 통과 기준이 완화된다. CUT을 높이면 gate가 해제되는 구간이 늘어난다. 반대 변경은 탐색을 공격적으로 제한한다.

MAXLEN: incumbent가 개선되면 target을 U-2로 갱신한다. adaptive subroot는 매 3번째 epoch에서 root 하한이 허용하면 추가로 2수 더 작은 speculative target(U-4)을 시험한다. 이 tighter cap으로 잘린 경로는 별도 카운터로 추적한다. 해당 cap의 실패를 최적성 하한 증가에 사용하지 않는다.

## 7. 계측 및 평가

기록하는 통계: beam expansions/legal/inverse/duplicate/admissible bound/enqueued, speculative ID prunes, tight-target prunes, prefix layers/switches/restarts, root vs subroot layers, X/CUT/target update 횟수, prefix improvements, peak RSS. 최종 해는 prefix 포함 원래 보드에서 재생한다.

초기 C 자동 튜닝 pilot은 31개 역사 보드, 0.5 CPU초, root-only 5/31 vs root+prefix 3/31 해결이었다. 과거 수동 설정과 최적해를 입력하지 않았다. 짧은 재시작 비용이 문제였으므로 지속 frontier 설계가 등장했다.

현재 신규 연구 구현과 600회 평가: [branch](https://github.com/Neogr1/24-Puzzle/tree/research/adaptive-prefix-beam), [run48788311694](https://github.com/Neogr1/24-Puzzle/actions/runs/48788311694). 코드: [prefix_beam.hpp](https://github.com/Neogr1/24-Puzzle/blob/research/adaptive-prefix-beam/src/prefix_beam.hpp). 비교는 Warm2, Rank-Tie, Prefix-Fixed, Prefix-Adaptive의 동일 5초 예산이다. 상세 결과/채택 여부는 [연구 문서](../research/adaptive-prefix-beam.md)를 기준으로 한다.

## 8. 발전 방향과 아직 없는 기능

현재 알고리즘은 arm마다 깊이 1의 시작 보드, 단일 frontier와 파라미터 feedback을 유지한다. 스크램블 특성에 따른 충분히 학습된 최적 정책이나 전역 자동 하이퍼파라미터 최적화를 완성했다는 의미는 아니다.

향후 후보: 깊이2~8의 유망 상태 추출, 중복 prefix 제거, 각 arm의 wall/CPU 시간당 해 개선량, 분기율과 frontier의 f 분포, 남은 목표까지의 slack/score 분포로 예산 조절, 여러 X/CUT arm의 성공률 통계, 보존된 frontier를 활용하는 점진적 widening. 검증 전 기능과 실제 구현을 구분한다.
