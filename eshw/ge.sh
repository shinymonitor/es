#!/bin/sh
# Gate count in NAND2 gate equivalents (GE) with yosys.
#
#   ./ge.sh [-P NAME=VALUE]... [-D NAME[=VALUE]]... top file.sv...
#
#   ./ge.sh es es.sv                      the CPU alone (no RAM)
#   ./ge.sh -P WIDTH=16 es es.sv
#   YOSYS=yowasp-yosys ./ge.sh es es.sv   another yosys binary
#
# Method: generic synthesis, flattened. Flip-flops are legalized to plain D flip-flops (enables and
# synchronous resets become logic), then ABC maps the logic to NAND2, NOR2 and NOT only. yosys's CMOS
# model (stat -tech cmos) counts transistors: NAND2 and NOR2 4, NOT 2, D flip-flop 16.
# GE = transistors / 4, so a NAND2 is 1 GE. Memories inside the top module count as flip-flops,
# so leave RAM out of the top module. Asynchronous resets and latches are not supported.

set -e

YOSYS=${YOSYS:-yosys}
params=""
defines=""

while [ $# -gt 0 ]; do
    case "$1" in
        -P) params="$params chparam -set $(echo "$2" | sed 's/=/ /') TOP;"; shift 2 ;;
        -D) defines="$defines -D$2"; shift 2 ;;
        -h|--help) sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) break ;;
    esac
done

if [ $# -lt 2 ]; then
    echo "usage: $0 [-P NAME=VALUE]... [-D NAME[=VALUE]]... top file..." >&2
    exit 1
fi

top=$1
shift
params=$(echo "$params" | sed "s/TOP/$top/g")

tmp=$(mktemp -d "${TMPDIR:-/tmp}/ge.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

script="read_verilog -sv $defines $*;
$params
synth -flatten -top $top -noabc;
dfflegalize -cell \$_DFF_P_ 01 -cell \$_DFF_N_ 01;
abc -g cmos2;
opt_clean;
tee -q -o $tmp/stat.txt stat -tech cmos;"

if ! "$YOSYS" -q -l "$tmp/log.txt" -p "$script" > /dev/null 2>&1; then
    grep -i "error" "$tmp/log.txt" >&2 || tail -20 "$tmp/log.txt" >&2
    exit 1
fi

awk -v top="$top" '
    /\$_[A-Z_]+_/       { n[$2] += $1 }
    /transistors/       { t = $NF }
    END {
        ff   = n["$_DFF_P_"] + n["$_DFF_N_"]
        comb = n["$_NAND_"] + n["$_NOR_"] + n["$_NOT_"] / 2
        printf "%s\n", top
        printf "  NAND2 %d, NOR2 %d, NOT %d, flip-flops %d\n", n["$_NAND_"], n["$_NOR_"], n["$_NOT_"], ff
        printf "  logic       %8.1f GE\n", comb
        printf "  flip-flops  %8.1f GE\n", t / 4 - comb
        printf "  total       %8.1f GE  (%d transistors)\n", t / 4, t
    }' "$tmp/stat.txt"
