# Adaptive risk versus recoverability (2026-12-17)

Offline experiment on the two archived public496 artifacts in rev8-hard-case-audit.md. 496 Rev8 cases, 42 misses, 7 recoverable by hindsight best of three other recorded full runs. No new solver execution.

Features at initial Beam completion: seed length minus forward_lower (not inverse_lower), seed length, initial Manhattan distance, beam_expanded, beam_duplicate / max(1,beam_legal), beam_improvements, beam_passes. Check forward_lower availability in actual solver before deploying. No known optimal length as feature. StandardScaler and LogisticRegression(C=.1), five stratified folds shuffled with seed42, cross_val_predict probability; scaler fitted within folds. Retrospective public corpus, exploratory feature selection, no independent holdout or calibrated deployment threshold.

| Features | OOF ROC-AUC | Top50 misses/recovered | Top77 | Top100 | Top150 | Conditional recovery AUC among misses |
|---|---:|---:|---:|---:|---:|---:|
| Gap | .830082 |21/1|27/2|29/2|32/3|.220408|
| Seed length | .885699 |18/2|26/3|30/4|37/5|.361224|
| Gap + seed | .890314 |22/1|27/2|30/3|36/5|.257143|
| All seven | .899413 |22/1|27/3|32/5|39/6|.314286|

The seven-feature score is a failure predictor, not a treatment-effect predictor. Among the 42 misses, higher risk correlates negatively with recovery by recorded alternative runs. Only seven positive recovery labels; conditional AUC highly uncertain. Top-K uses hindsight cohort ranking, not a deployable single-board threshold. No evidence that switching improves same-budget performance. Do not train a recovery classifier on seven events.

Next: randomized paired same-budget interventions on a broader corpus, log seed-time features and per-arm marginal length deltas. Compare fixed Rev8, alternative ranking, and risk-gated policy using frozen thresholds and independent boards. Keep the 35 persistent misses as selected diagnostics, not promotion data. No production changes. Direct clone unavailable due to DNS; no workflow dispatch tool exposed.
