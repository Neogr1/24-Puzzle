#pragma once
// Tuple order: score, first reversal, period, width. Score IDs match the probes.
// All inputs use a single schedule. No per-instance dispatch or known distance.
struct Pass{int m,f,p,w;};
constexpr Pass opening[]={{2,181,0,512},{2,0,0,2048},{2,181,0,8192},{2,0,0,8192}};
// Mixed restarts without any second-neighbor score.
constexpr Pass classic[]={
 {2,0,32,2048},{3,0,16,2048},{1,0,20,8192},{2,-8,0,16384},
 {4,0,0,16384},{0,0,24,16384},{3,0,32,16384},{2,181,0,32768},
 {1,0,16,16384},{2,8,0,16384},{2,0,0,32768}
};
// Primary. Use the low-cost cover of 31 first, then the remaining broad retry.
// The final passes use any remaining time on other starts.
constexpr Pass primary[]={
 {2,0,32,2048},{3,0,16,2048},{6,-8,0,4096},{8,181,0,4096},
 {1,0,20,6656},{0,0,24,16384},{2,-8,0,16384},{3,0,32,11264},
 {4,0,0,16384},{7,16,0,8192},{1,0,16,16384},{2,181,0,32768},{2,0,0,32768}
};
// Secondary. Try alternate score mixtures, with the most expensive restarts later.
constexpr Pass alternative[]={
 {7,16,0,4096},{8,-8,0,4096},{3,0,16,2048},{2,0,32,2048},
 {7,181,0,4096},{1,0,20,6656},{2,-8,0,16384},{3,0,32,11264},
 {4,0,0,16384},{0,0,24,13312},{8,0,8,8192},{2,181,0,32768},{1,0,0,32768}
};
// Follow-up arm 24. Shift the reversal to three and five moves.
// Reserve the wide reverse-only pass for after the low-cost 31-case cover.
constexpr Pass shifted[]={
 {8,-8,0,4096},{1,-3,0,3072},{2,0,32,2048},{3,0,16,2048},
 {0,0,24,16384},{2,-5,0,3072},{1,0,20,6656},{3,0,32,11264},
 {4,0,0,16384},{7,16,0,8192},{2,181,0,32768},{2,0,0,32768},
 {2,8,0,32768},{1,0,16,16384}
};
// Experimental arm 25. First fix large gaps, then narrow complementary passes.
// Use the joint cover for public and Korf, with extra restarts if time permits.
constexpr Pass compact[]={
 {7,-8,0,4096},{8,-2,0,1536},{3,0,8,512},{3,-6,0,512},
 {4,0,32,512},{3,2,0,512},{2,0,32,2048},{0,0,12,1536},
 {3,0,20,1536},{3,0,32,11264},{0,0,24,16384},{4,0,0,16384},
 {1,0,20,6656},{2,181,0,32768},{2,0,0,32768},{1,0,16,16384}
};
