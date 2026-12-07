# 빈칸 연결요소 기반 Dual PDB 연구

[English](dual-pdb.en.md) | [문서 목차](../README.md)

2026-12-07, 기준 커밋 907fdc482ffb9868d780ba6845544e963921ca740beaf0051eaa3b7b4335da79. 기존 생성기는 목표 빈칸 B를 고정한다. s[i]는 i 위치의 타일, z는 현재 빈칸 위치다. 실제 타일을 시작 위치로 재명명하고 풀이 경로를 역전하면 i != z인 타일 i가 s[i] 위치에 있으며 물리적 빈칸은 B, 목표 빈칸은 z가 된다. 목표 패턴 G의 여집합에서 z가 B와 동일한 연결요소에 속할 때만 기존 고정 목표 PDB를 조회한다. 종료 빈칸이 B까지 패턴 비용 0으로 이동 가능하기 때문이다. 조회 키는 G의 각 i에 대해 s[i], Zero-Aware의 물리적 빈칸은 B다. 조건 불충족 시 해당 위치의 실제 타일 MD만 사용한다. 비중첩 위치 그룹 및 누락 실제 타일(목표 빈칸 칸 포함)의 MD를 합하고 기존 하한과 max를 취한다. 허용성은 보장하지만 일관성은 보장하지 않는다. Regular와 Dual 혼합은 원래 실제 타일 마스크(Dual은 i가 아닌 s[i])가 비중첩일 때만 가능하다.

독립 3x3 전수 검증: [코드](../../benchmarks/dual_mixed_audit.py), [CSV](../../benchmarks/dual_mixed_audit.csv). 목표 빈칸 8, 그룹 (0,1,3,4), (2,5,6,7). 구체 BFS 정확 거리 및 독립 추상 0-1 BFS, 181440개 전체 도달 상태, 483840개 방향성 이동. Gated Base/Zero는 기존 Zero-Aware보다 6133/10433개 개선, 허용성 위반 0, 일관성 위반 3238/6156개. Ungated Base는 830개 허용성 위반. 혼합 cover는 이 분할에서 추가 이득 없음. 5x5 전체 탐색 개선은 미검증. Intel Xeon Platinum 8573C, Linux 6.18.64 x86_64/glibc 2.41, Python 3.13.5(GCC 14.2.0), 단일 Python 프로세스, affinity 미고정. PDB 생성 포함 전체 4.73초, peak RSS 164004 KiB, exit 0. 샌드박스 /mnt/data/dual_mixed_audit.py 및 dual_mixed_audit.log, 정상 종료. 재현: python benchmarks/dual_mixed_audit.py /tmp/dual.csv.

다음: 기존 5x5 PDB를 활용한 opt-in 전체 조회 audit, 얕은 정확 BFS와 목표/빈칸 규약 검증, 증분 일치 검사, 비일관 하한 재개방/증명 처리 검토, 동일 예산 paired 탐색 및 경로 replay. 기존 추천 6666과 비교하고 기본 모델 유지. 혼합 cover는 별도 이득 확인 전 보류.

## 5×5 C++ 평가기 구현 (2026-12-07)

`src/dual_pdb.hpp`에 고정 목표 빈칸 연결요소 검사 및 MD fallback 평가기를 구현. 독립 3타일 명시 빈칸 0-1 BFS PDB 8개를 생성한 C++ 테스트에서 깊이 12 이하 정확 상태 42,272개 중 98개 개선(합계 +196, 최대 +2), 160회 비역행 walk 1,000개 중 63개 개선(합계 +140, 최대 +4), 하한 위반 0. Walk는 알려진 경로 길이 160을 상한으로 검사한 것이며 최적성 검증은 아님. GCC 14.2.0 -std=c++20 -O3 -Wall -Wextra -Werror, Intel Xeon Platinum 8573C, Linux 6.18.64, 단일 프로세스, affinity 미고정, PDB 생성 포함 wall 0.10초, peak RSS 16,000 KiB, exit 0. 직접 샌드박스 /mnt/data/dual-rd/test.log. [CSV](../../benchmarks/dual_cpp_pilot.csv). 재현: `g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/dual_pdb_test.cpp -o /tmp/dual_test && /tmp/dual_test`. CTest에 등록.

`dual-audit` 명령과 [6666 감사 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-dual.yml)를 추가. 기존 실제 6666 Zero-Aware PDB 재사용, 깊이 12 정확 BFS 및 Korf50/OwnUniform100 하한·조회 시간·RSS를 측정. 이 통합 명령은 로컬 전체 저장소 빌드 불가(DNS 제한)로 CI 검증 대기. 아직 탐색 경로에는 연결하지 않았으며 실제 6666 결과와 비일관성 처리 검증 후 진행. 추천 모델 변경 없음.

## 실제 6666 감사 완료 및 혼합 잔차 후보 (2026-12-07)

[Run 47740794185](https://github.com/Neogr1/24-Puzzle/actions/runs/47740794185), artifact 16026280340 (SHA-256 1758c030f4a93402ac9d89e8d3a285df1a9e8398548fd1a1898adb2e447864d6 일치), 기준 커밋 72aa3133. 실제 6666 Zero-Aware/Direct/Packed/전치 대칭 사용. 두 코퍼스 모두 깊이 12 정확 BFS 42,272개, 기존 대비 개선 56개, 하한 위반 0. Korf50 3/50 및 OwnUniform100 6/100 개선, 각각 평균 +0.12, 최대 +2. 평균 1회 조회(regular/dual)는 Korf 3539/1906ns, OwnUniform 3024/1867ns; 소수 root에서 cold/cache 영향이 섞인 진단값으로 탐색 노드 비용과 다름. Intel Xeon 6975P-C, Ubuntu 26.04.1, GCC 15.2.0, CPU 하나 고정, PDB 로딩 포함 wall 11.38/11.32초 및 최대 RSS 939568/939612KiB. [요약 CSV](../../benchmarks/dual_6666_audit_summary.csv). 전체 빌드/CTest 성공([Run 47740794150](https://github.com/Neogr1/24-Puzzle/actions/runs/47740794150)). 기존 gated 단독을 매 노드에 추가할 근거는 약함.

새 가설: G가 현재 빈칸 z를 포함하지 않는다면, 역변환된 시작 상태 S의 고정 목표 T까지 정확 추상 거리에서 실제 역변환 목표 T_z(그룹 목표 위치, 빈칸 z)의 고정 목표까지 정확 추상 거리를 빼면 삼각부등식에 의해 안전한 하한이다. penalty는 그룹당 25개만 캐싱. z가 G에 속하면 MD fallback. 보정은 blank-minimum table이 아니라 정확 Zero-Aware에서만 사용. Regular와 Dual 각각의 MD 초과분을 실제 타일 마스크로 표현하고, 양쪽의 비중첩 그룹 조합에 대해 최대 잔차를 구한다. 두 분할 내부가 각각 비중첩이므로 Dual 양의 잔차 부분집합을 열거하고 충돌하는 Regular 잔차만 제거하면 정확 최대 cover를 계산 가능. 전치 분할을 섞을 때 실제 타일 번호로 마스크 역전치. 기존 하한을 지배하며 허용적이지만 비일관 가능.

직접 샌드박스 `/mnt/data/dual-correction/test.log` 완료: 5×5 독립 3타일 PDB 8개, 정확 BFS 42,272개 및 walk160 10,000개 모두 상한 위반 0. 보정 단독은 추가 개선 0. 혼합 cover는 walk에서 보정+기존 max보다 764개 개선, 평균 +0.1554, 최대 +4; 정확 BFS 추가 개선 0. 별도로 10,000개 무작위 4+4 그룹 cover에서 양쪽 전체 256개 부분집합 완전 열거와 일치. GCC 14.2.0 -std=c++20 -O3 -Wall -Wextra -Werror, Xeon Platinum 8573C, Linux 6.18.64, 단일 프로세스, affinity 미고정, PDB 생성 포함 wall 0.20초/RSS 16128KiB, exit 0. [CSV](../../benchmarks/dual_mixed_cpp_pilot.csv). 로컬 테스트 재현: g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/dual_pdb_test.cpp -o /tmp/dual_test && /tmp/dual_test. 전체 통합 빌드는 CI에서 확인 필요(DNS 제한).

`--dual-mixed` 실험 옵션은 기존 Grouped OPEN에 연결; 현재 full mixed 재평가로 정확성을 우선하고 regular incremental 경로와 분리. lower-g 재도착 시 기존 OPEN 구현 재개방 경로 사용, lazy consistency 가정은 mixed 계산에 적용하지 않음. root tracking/reclaim 및 dynamic 혼합 비활성. [paired Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-dual-mixed.yml): 실제 6666 Korf50/OwnUniform100 감사, 깊이 12/증분 인터페이스 검증, Korf50 및 Stress30 각각 baseline/mixed 10초 500만 레코드, 동일 샤드 CPU, 경로 검증과 커버리지/품질/RSS 집계. 실험 후보이며 최적화/속도 개선 및 전체 탐색 품질은 아직 미확정. 기본 모델 유지. 결과가 유망하면 per-node 동적 배열 할당과 full lookup 제거, 실제 증분 캐시 구현; 품질/시간 불리하면 미채택 및 다른 연구 전환.
