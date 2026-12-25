#!/bin/bash
# winegdb.sh -x SCRIPT --args PROGRAM.exe ...: `gdb -batch` for a Windows program under Wine. winedbg starts the program
# and passes on what gdb asks. The script's `run` becomes `continue`.
script=$2 program=$4
shift 4
port=$((20000 + $$ % 20000))
winedbg --gdb --no-start --port $port "$(winepath -w "$program")" "$@" &
for _ in $(seq 100); do
    ss -Hltn "sport = :$port" | grep -q . && break
    sleep .1
done
sed 's/^run$/continue/' "$script" > "$script.wine"
gdb -q -batch -ex "file $program" -ex "target remote localhost:$port" -x "$script.wine"
wait
