# 빈칸 연결요소 기반 Dual PDB 연구

[English](dual-pdb.en.md) | [문서 목차](../README.md)

2026-12-07, 기준 커밋 907fdc482ffb9868d780ba6845544e963921ca740beaf0051eaa3b7b4335da79. 기존 생성기는 목표 빈칸 B를 고정한다. s[i]는 i 위치의 타일, z는 현재 빈칸 위치다. 실제 타일을 시작 위치로 재명명하고 풀이 경로를 역전하면 i != z인 타일 i가 s[i] 위치에 있으며 물리적 빈칸은 B, 목표 빈칸은 z가 된다. 목표 패턴 G의 여집합에서 z가 B와 동일한 연결요소에 속할 때만 기존 고정 목표 PDB를 조회한다. 종료 빈칸이 B까지 패턴 비용 0으로 이동 가능하기 때문이다. 조회 키는 G의 각 i에 대해 s[i], Zero-Aware의 물리적 빈칸은 B다. 조건 불충족 시 해당 위치의 실제 타일 MD만 사용한다. 비중첩 위치 그룹 및 누락 실제 타일(목표 빈칸 칸 포함)의 MD를 합하고 기존 하한과 max를 취한다. 허용성은 보장하지만 일관성은 보장하지 않는다. Regular와 Dual 혼합은 원래 실제 타일 마스크(Dual은 i가 아닌 s[i])가 비중첩일 때만 가능하다.

독립 3x3 전수 검증: [코드](../../benchmarks/dual_mixed_audit.py), [CSV](../../benchmarks/dual_mixed_audit.csv). 목표 빈칸 8, 그룹 (0,1,3,4), (2,5,6,7). 구체 BFS 정확 거리 및 독립 추상 0-1 BFS, 181440개 전체 도달 상태, 483840개 방향성 이동. Gated Base/Zero는 기존 Zero-Aware보다 6133/10433개 개선, 허용성 위반 0, 일관성 위반 3238/6156개. Ungated Base는 830개 허용성 위반. 혼합 cover는 이 분할에서 추가 이득 없음. 5x5 전체 탐색 개선은 미검증. Intel Xeon Platinum 8573C, Linux 6.18.64 x86_64/glibc 2.41, Python 3.13.5(GCC 14.2.0), 단일 Python 프로세스, affinity 미고정. PDB 생성 포함 전체 4.73초, peak RSS 164004 KiB, exit 0. 샌드박스 /mnt/data/dual_mixed_audit.py 및 dual_mixed_audit.log, 정상 종료. 재현: python benchmarks/dual_mixed_audit.py /tmp/dual.csv.

다음: 기존 5x5 PDB를 활용한 opt-in 전체 조회 audit, 얕은 정확 BFS와 목표/빈칸 규약 검증, 증분 일치 검사, 비일관 하한 재개방/증명 처리 검토, 동일 예산 paired 탐색 및 경로 replay. 기존 추천 6666과 비교하고 기본 모델 유지. 혼합 cover는 별도 이득 확인 전 보류.
