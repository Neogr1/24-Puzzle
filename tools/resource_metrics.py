"""Explicit timing and memory diagnostics; retain the historical 250ms tolerance."""
import math

def time_metrics(times, budget):
    times = list(times)
    if not times or not math.isfinite(budget) or budget <= 0 or any(not math.isfinite(t) or t < 0 for t in times):
        raise ValueError('invalid timing sample')
    return {'over_budget_strict': sum(t > budget for t in times),
            'over_budget_250ms': sum(t > budget + .25 for t in times),
            'max_overrun_seconds': max(0., max(times) - budget)}

def phase_a_metrics(stats, budget):
    """Report quality and resources separately; unknown data never passes a gate."""
    complete = stats['solved'] == stats['cases'] and stats['cases'] > 0
    rss = stats.get('max_rss_mib')
    mem = None if rss is None or not stats.get('rss_complete',True) else 0 <= rss <= 2048
    time_ok = stats.get('over_budget_250ms') == 0
    known = all(stats.get(k) is not None for k in ('exact_rate', 'mean_extra_moves', 'max_extra_moves'))
    intermediate = complete and stats['exact_rate'] >= .97 and stats['mean_extra_moves'] <= .08 and stats['max_extra_moves'] <= 4 if known else None
    final = complete and stats['exact_rate'] >= .99 and stats['mean_extra_moves'] <= .02 and stats['max_extra_moves'] <= 2 if known else None
    comparable = budget == 30 and mem is True and time_ok
    return {'memory_within_2gib': mem, 'timing_within_250ms': time_ok,
            'phase_a_intermediate_quality': intermediate, 'phase_a_final_quality': final,
            'phase_a_intermediate_gate': bool(comparable and intermediate) if known else None,
            'phase_a_final_gate': bool(comparable and final) if known else None}
