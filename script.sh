#!/bin/sh

SHARED_DIR="/shared"
LOCK_FILE="$SHARED_DIR/.lock"

CONTAINER_ID=$(cat /proc/sys/kernel/random/uuid)
COUNTER=0

while true; do 
  COUNTER=$((COUNTER + 1))

  CREATED_FILE=$(
    flock -x 9
    i=1
    while true; do 
      FILENAME=$(printf "%03d" "$i")
      FILEPATH="$SHARED_DIR/$FILENAME"

      if [ ! -e "$FILEPATH" ]; then
        printf "%s %d\n" "$CONTAINER_ID" "$COUNTER" > "$FILEPATH"
        echo "$FILEPATH"
        break
      fi 
      i=$((i + 1))
    done
    ) 9>"$LOCK_FILE"

    sleep 1

    rm -f "$CREATED_FILE"

    sleep 1
done
