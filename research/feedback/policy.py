"""Each callback runs a fresh width-8192 search with upper bound 181."""

FORWARD = 0
ALTERNATING = 2  # reverse first, then change sides every 24 moves


def split(search):
    """Spend two passes, assigning each fixed table to one direction."""
    return min(search("trace", FORWARD), search("hard3", ALTERNATING), key=len)


def retry(search):
    """When changing direction helps, try a second ranking in that direction."""
    first = search("trace", FORWARD)
    second = search("trace", ALTERNATING)
    if len(second) < len(first):
        return min(second, search("hard3", ALTERNATING), key=len)
    return first
