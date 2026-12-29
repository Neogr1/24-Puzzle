#!/bin/bash
set -euo pipefail
head -1 spot.in >only.in
grep '^351 ' batchX.in >one.in
awk '$1<50000' batchA.in batchB.in >cal.in
