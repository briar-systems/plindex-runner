#!/usr/bin/env bash
# one perf process and one supervised R/G/D/G exchange per observation
set -eu
exe=$1 mode=$2 events=$3 raw=$4 output=$5
mkfifo control ack events replies
trap 'rm -f control ack events replies' EXIT
(
    exec 3<>control 4<>ack 5<>events 6<>replies
    exchange() {
        IFS= read -r -N 1 -u 5 event
        [[ $event = "$1" ]]
        printf '%s\n' "$2" >&3
        IFS= read -r -u 4 reply
        [[ $reply = ack ]]
        printf G >&6
    }
    exchange R enable
    exchange D disable
) &
gate=$!
if perf stat -D -1 --control=fifo:control,ack --no-scale --no-big-num -x ';' \
    -o "$raw" -e "$events" -- "$exe" "$mode" <batch.bin >"$output"; then
    wait "$gate"
else
    kill "$gate" 2>/dev/null || :
    wait "$gate" || :
    exit 1
fi
