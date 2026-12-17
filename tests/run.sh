#!/usr/bin/env bash
# Runs the patched game code in qemu-ppc64. Needs python3, qemu-ppc64 and work/patched.elf (./mod.sh patch).
cd "$(dirname "$0")"; bad=0
for t in gameplay overlay weapons visibility health_bars; do
    out=$(python3 test_$t.py 2>&1); echo "$out" | grep -E '^(FAIL|SKIP|FAULT|Traceback|work/)' || true
    echo "$t: $(echo "$out" | grep -c '^PASS') passed"
    echo "$out" | grep -q '^ALL PASS' || { echo "$t: FAILED"; echo "$out" | tail -5; bad=1; }
done
exit $bad
