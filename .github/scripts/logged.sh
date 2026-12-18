#!/usr/bin/env bash
# Run a command; on failure publish the end of its output as a check
# annotation, readable through the public API without downloading logs.
#   .github/scripts/logged.sh <title> <command...>
title="$1"; shift
log="$(mktemp)"
set -o pipefail
"$@" 2>&1 | tee "$log"
status=$?
if [[ $status -ne 0 ]]; then
    msg="$(grep -v '^\s*$' "$log" | tail -n 120 | sed -e 's/%/%25/g' -e 's/\r//g' | awk '{printf "%s%%0A", $0}')"
    echo "::error title=$title failed::$msg"
fi
exit $status
