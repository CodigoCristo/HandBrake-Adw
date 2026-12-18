#!/usr/bin/env bash
# Run a command; on failure publish the end of its output as check
# annotations (readable through the public API without downloading logs).
# Annotations are limited to ~4 KB each, so the last 12 KB are split in parts.
#   .github/scripts/logged.sh <title> <command...>
title="$1"; shift
log="$(mktemp)"
set -o pipefail
"$@" 2>&1 | tee "$log"
status=$?
if [[ $status -ne 0 ]]; then
    tail -c 12000 "$log" | sed -e 's/\r//g' > "$log.tail"
    split -b 3500 -d "$log.tail" "$log.part."
    for part in "$log.part."*; do
        msg="$(sed -e 's/%/%25/g' "$part" | awk '{printf "%s%%0A", $0}')"
        echo "::error title=$title failed ($(basename "$part" | sed 's/.*part\.//'))::$msg"
    done
fi
exit $status
