#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
#
# test-wlnk.sh
# Smoke test of the wlnk tool: exit codes and where output goes.
#
#   test-wlnk.sh <path to wlnk>

set -u

wlnk=$1
failed=0

# check <what> <empty|nonempty> <text>: fails unless <text> is as wanted
check() {
    case "$2:$3" in
    empty:) ;;
    nonempty:?*) ;;
    *)
        echo "FAIL: $1 should be $2"
        failed=1
        ;;
    esac
}

# expect <code> <stdout: empty|nonempty> <stderr: empty|nonempty> <args...>
expect() {
    code=$1 want_out=$2 want_err=$3
    shift 3
    out=$("$wlnk" "$@" 2>/dev/null)
    got=$?
    err=$("$wlnk" "$@" 2>&1 >/dev/null)
    if [ "$got" -ne "$code" ]; then
        echo "FAIL: wlnk $*: exit $got, expected $code"
        failed=1
    fi
    check "wlnk $*: stdout" "$want_out" "$out"
    check "wlnk $*: stderr" "$want_err" "$err"
}

expect 0 nonempty empty version
expect 0 nonempty empty --help
expect 0 nonempty empty -h
expect 0 nonempty empty version --help
expect 2 empty nonempty
expect 2 empty nonempty bogus
expect 2 empty nonempty --bogus version
expect 2 empty nonempty version extra

# The version is one line, starting with X.Y.Z
version=$("$wlnk" version)
if ! printf '%s\n' "$version" | grep -Eqx '[0-9]+\.[0-9]+\.[0-9]+.*'; then
    echo "FAIL: wlnk version: unexpected output: $version"
    failed=1
fi

exit "$failed"
