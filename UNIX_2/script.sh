#!/bin/sh

shared_dir=${SHARED_DIR:-/shared}
mkdir -p "$shared_dir" || exit 1

IFS= read -r container_id < /proc/sys/kernel/random/uuid || exit 1
counter=1

exec 9>>"$shared_dir/lock"

stop=0
trap 'stop=1' HUP INT TERM

while [ "$stop" -eq 0 ]; do

    flock -x 9 || exit 1

    number=1
    while :; do
        filename=$(printf '%03d' "$number")
        file="$shared_dir/$filename"

        if [ ! -e "$file" ]; then
            break
        fi

        number=$((number + 1))
    done

    if ! printf '%s %s\n' "$container_id" "$counter" > "$file"; then
        rm -f -- "$file"
        exit 1
    fi

    flock -u 9 || exit 1

    sleep 1

    flock -x 9 || exit 1
    rm -f -- "$file" || exit 1
    flock -u 9 || exit 1

    if [ "$stop" -ne 0 ]; then
        break
    fi

    sleep 1
    counter=$((counter + 1))
done