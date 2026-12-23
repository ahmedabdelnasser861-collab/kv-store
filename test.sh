#!/bin/bash
# Tests for the key-value store

KV="$PWD/kv"
cd "$(mktemp -d)"

check() {
    if [ "$2" = "$3" ]; then
        echo "PASS: $1"
    else
        echo "FAIL: $1 (expected '$3', got '$2')"
        exit 1
    fi
}

$KV set city chemnitz
check "set and get" "$($KV get city)" "chemnitz"

$KV set city munich
check "last value wins" "$($KV get city)" "munich"

truncate -s -4 data.log
check "broken line is skipped" "$($KV get city)" "chemnitz"

$KV set food pizza
check "save works after a crash" "$($KV get food)" "pizza"

$KV del food
check "delete" "$($KV get food)" "not found"

echo "All tests passed"