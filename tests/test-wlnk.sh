#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
#
# test-wlnk.sh
# Smoke test of the wlnk tool: exit codes and where output goes, and
# the phys sysfs knows, when there are any.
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

expect 0 nonempty empty phy --help
expect 0 nonempty empty phy show --help
expect 2 empty nonempty phy
expect 2 empty nonempty phy bogus
expect 2 empty nonempty phy show
expect 2 empty nonempty phy show --name a --ifname b
expect 2 empty nonempty phy show --index abc
expect 2 empty nonempty phy show --index -1
expect 2 empty nonempty phy show --index 4294967296
expect 0 nonempty empty phy list --help
expect 2 empty nonempty phy list extra

# Not found, or no nl80211: a failed lookup either way
expect 1 empty nonempty phy show --name wlnk-test-no-such-phy
expect 1 empty nonempty phy show --ifname wlnk-test-no
expect 1 empty nonempty phy show --index 4294967295

# Every phy sysfs knows: it is in the list, and --name and --index show
# the same phy
for dir in /sys/class/ieee80211/*; do
    [ -e "$dir/index" ] || continue
    name=${dir##*/}
    index=$(cat "$dir/index")
    if ! list=$("$wlnk" phy list) ||
        ! printf '%s\n' "$list" | grep -Fqw -- "$name"; then
        echo "FAIL: wlnk phy list: $name missing"
        failed=1
    fi
    by_name=$("$wlnk" phy show --name "$name")
    by_index=$("$wlnk" phy show --index "$index")
    if ! printf '%s\n' "$by_name" | grep -qx "name: $name"; then
        echo "FAIL: wlnk phy show --name $name: $by_name"
        failed=1
    fi
    if [ "$by_name" != "$by_index" ]; then
        echo "FAIL: wlnk phy show: --name $name and --index $index differ"
        failed=1
    fi
done

# The version is one line, starting with X.Y.Z
version=$("$wlnk" version)
if ! printf '%s\n' "$version" | grep -Eqx '[0-9]+\.[0-9]+\.[0-9]+.*'; then
    echo "FAIL: wlnk version: unexpected output: $version"
    failed=1
fi

exit "$failed"
