#!/bin/bash
# Original, AI-assisted (Claude), LGPL-2.1-or-later.
# Checks the z-order candidate's CI gate on synthetic inputs, without Wine:
# scripts/compare-tests.py (paired units), wl-stack.py (WAYLAND_DEBUG
# replay) and scripts/lib/zorder-verdict.sh (one step's verdict). The cases
# include the ones of the v3 cross review (2026-12-09) that a gate must not
# pass: a compositor lost only by the candidate, a baseline timeout, a
# missing candidate unit, two timeouts, a set_position on an orphaned
# subsurface, too few order rounds, and failures seen before a compositor
# abort.
# Usage: bash scripts/selftest-zorder-gate.sh   (exit 0 when every case holds)
set -uo pipefail
HERE="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
export WL_STACK="$HERE/docs/wine-repro/winewayland-cad/wl-stack.py"
. "$HERE/scripts/lib/zorder-verdict.sh"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
fails=0 cases=0
# expect NAME WANTED-STATUS COMMAND...
expect() {
    local name="$1" want="$2" got; shift 2
    "$@" > "$T/last.txt" 2>&1; got=$?
    cases=$((cases + 1))
    if [ "$got" = "$want" ]; then echo "ok   $name (exit $got)"
    else echo "FAIL $name: exit $got, wanted $want"; sed 's/^/     /' "$T/last.txt" | tail -15; fails=$((fails + 1)); fi
}

# ---- compare-tests.py -------------------------------------------------
# unit JSON: unit KEY FINISHED EXIT FAIL_AT_JSON [ENDED]; a finished unit's
# main process is named by the launcher and printed its summary
unit() {
    printf '"%s": {"finished": %s, "main_pid": "0020", "main_finished": %s, "tests": 100, "todo": 0, "flaky": 0, "failures": %s, "skipped": 0, "fail_at": %s, "fail_msg": {}, "exit": %s%s}' \
        "$1" "$2" "$2" "$(python3 -c 'import json,sys; print(sum(json.loads(sys.argv[1]).values()))' "$4")" "$4" "$3" \
        "$([ "${5:-0}" = 1 ] && echo ', "compositor_ended": true')"
}
# results DIR UNIT-JSON...: writes DIR/results-wayland.json
results() { local d="$1"; shift; mkdir -p "$d"; (IFS=,; echo "{$*}") > "$d/results-wayland.json"; }
cmp_case() { python3 "$HERE/scripts/compare-tests.py" compare "$T/$1/v" "$T/$1/s" "${@:2}"; }
K=user32.x86_64.msg K2=user32.i386.msg
ALL="$K $K2"

results "$T/c1/v" "$(unit $K true '"1"' '{"msg.c:10": 1}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c1/s" "$(unit $K true '"1"' '{"msg.c:10": 1, "msg.c:20": 1}')" "$(unit $K2 true '"1"' '{}')"
expect "compare: completed pair, new candidate failure" 1 cmp_case c1 --require-complete --expect-units "$ALL"

results "$T/c2/v" "$(unit $K true '"1"' '{"msg.c:10": 1}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c2/s" "$(unit $K false '"1"' '{"msg.c:10": 1, "msg.c:30": 1}' 1)" "$(unit $K2 true '"1"' '{}')"
expect "compare: compositor lost by the candidate only" 2 cmp_case c2 --require-complete --expect-units "$ALL"
expect "compare: compositor lost, without --require-complete" 2 cmp_case c2
cp "$T/last.txt" "$T/c2.md"
expect "compare: the candidate's failures kept as evidence" 0 grep -q 'msg.c:30' "$T/c2.md"

results "$T/c3/v" "$(unit $K false '"124"' '{"msg.c:10": 1}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c3/s" "$(unit $K true '"1"' '{"msg.c:10": 1, "msg.c:40": 1}')" "$(unit $K2 true '"1"' '{}')"
expect "compare: baseline timeout, candidate assertion" 2 cmp_case c3 --require-complete --expect-units "$ALL"

results "$T/c4/v" "$(unit $K true '"1"' '{}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c4/s" "$(unit $K2 true '"1"' '{}')"
expect "compare: candidate unit missing" 2 cmp_case c4 --require-complete --expect-units "$ALL"
expect "compare: candidate unit missing, no unit list" 2 cmp_case c4 --require-complete

results "$T/c5/v" "$(unit $K false '"124"' '{}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c5/s" "$(unit $K false '"124"' '{}')" "$(unit $K2 true '"1"' '{}')"
expect "compare: both sides time out" 2 cmp_case c5 --require-complete --expect-units "$ALL"

results "$T/c6/v" "$(unit $K true '"1"' '{"msg.c:10": 1}')"
results "$T/c6/s" "$(unit $K true '"1"' '{"msg.c:10": 1}')"
expect "compare: an expected unit missing on both sides" 2 cmp_case c6 --require-complete --expect-units "$ALL"

results "$T/c7/v" "$(unit $K true '"1"' '{"msg.c:10": 1}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c7/s" "$(unit $K true '"1"' '{}')" "$(unit $K2 true '"1"' '{}')"
expect "compare: complete pairs, one failure fixed" 0 cmp_case c7 --require-complete --expect-units "$ALL"

expect "compare: a new failure at a known flaky location" 0 cmp_case c1 --require-complete --expect-units "$ALL" \
    --known-flaky "msg.c:20"
expect "compare: a known flaky location does not hide another" 1 cmp_case c3 --known-flaky "msg.c:20"

results "$T/c8/v" "$(unit $K true '"1"' '{"msg.c:792": 1}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c8/s" "$(unit $K true '"1"' '{"msg.c:900": 1}')" "$(unit $K2 true '"1"' '{}')"
expect "compare: a vanished flaky failure does not pair away a new one" 1 cmp_case c8 --require-complete \
    --expect-units "$ALL" --known-flaky "msg.c:792"
results "$T/c9/v" "$(unit $K true '"1"' '{"msg.c:10": 1}')" "$(unit $K2 true '"1"' '{}')"
results "$T/c9/s" "$(unit $K true '"1"' '{"msg.c:30": 1}')" "$(unit $K2 true '"1"' '{}')"
expect "compare: the gate compares exact locations (no moved lines)" 1 cmp_case c9 --require-complete --expect-units "$ALL"

# summarize: the main process's summary, not a child's, marks a finished unit
# logs DIR: two units, win32u (main summary after a child's) and msg (only
# child summaries, then exit 1 - the main process ended on a Wayland error)
logs() {
    mkdir -p "$1/logs"
    printf 'winum-main-pid: 0020\n0208:win32u: 47 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\nwin32u.c:10: Test failed: x\n0020:win32u: 37896 tests executed (156 marked as todo, 0 as flaky, 4 failures), 0 skipped.\nwinum-main-exit: 4\nexit=4\n' \
        > "$1/logs/win32u.x86_64.win32u.log"
    printf 'winum-main-pid: 0150\nmsg.c:14613: Test failed: got 1\n016c:msg: 19 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\n017c:msg: 19 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\nexit=1\n' \
        > "$1/logs/user32.x86_64.msg.log"
    printf 'winum-main-pid: 0040\n0040:clipboard: 120 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\nwinum-main-exit: 0\n' \
        > "$1/logs/user32.x86_64.clipboard.log"
    python3 "$HERE/scripts/compare-tests.py" summarize "$1/logs" > "$1/results-wayland.json"
}
# logs2 DIR: the main process named by the launcher, and units where only a
# child's summary is there
logs2() {
    mkdir -p "$1/logs"
    # launcher line naming the main process: its summary is there / only a
    # child's (one failure, the parent's exit 1 matching it) is
    printf 'winum-main-pid: 0030\n0048:input: 5 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\n0030:input: 900 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\nwinum-main-exit: 0\n' \
        > "$1/logs/user32.x86_64.input.log"
    printf 'winum-main-pid: 0030\nedit.c:5: Test failed: x\n0048:edit: 900 tests executed (0 marked as todo, 0 as flaky, 1 failure), 0 skipped.\nexit=1\n' \
        > "$1/logs/user32.x86_64.edit.log"
    printf 'edit.c:5: Test failed: x\n0048:edit: 900 tests executed (0 marked as todo, 0 as flaky, 1 failure), 0 skipped.\nexit=1\n' \
        > "$1/logs/user32.i386.edit.log"
    # the main process prints a clean summary, then times out / is killed:
    # the launcher never saw it exit
    printf 'winum-main-pid: 0030\n0030:menu: 900 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\nexit=124\n' \
        > "$1/logs/user32.x86_64.menu.log"
    printf 'winum-main-pid: 0030\n0030:menu: 900 tests executed (0 marked as todo, 0 as flaky, 0 failures), 0 skipped.\nexit=137\n' \
        > "$1/logs/user32.i386.menu.log"
    python3 "$HERE/scripts/compare-tests.py" summarize "$1/logs" > "$1/results-wayland.json"
}
logs "$T/s1/v"; logs "$T/s1/s"; logs2 "$T/s2/v"; logs2 "$T/s2/s"
main_finished() { python3 -c 'import json,sys; r=json.load(open(sys.argv[1]))[sys.argv[2]]; sys.exit(0 if r["main_finished"] else 1)' "$@"; }
expect "summarize: main summary after a child's, exit = failures" 0 main_finished "$T/s1/v/results-wayland.json" win32u.x86_64.win32u
expect "summarize: one summary, no exit line (exit 0)" 0 main_finished "$T/s1/v/results-wayland.json" user32.x86_64.clipboard
expect "summarize: launcher-named main process printed its summary" 0 main_finished "$T/s2/v/results-wayland.json" user32.x86_64.input
expect "summarize: main summary, then a timeout (exit 124)" 1 main_finished "$T/s2/v/results-wayland.json" user32.x86_64.menu
expect "summarize: main summary, then a kill (exit 137)" 1 main_finished "$T/s2/v/results-wayland.json" user32.i386.menu
expect "compare: a summary followed by a timeout does not pass the gate" 2 cmp_case s2 --require-complete \
    --expect-units "user32.x86_64.menu user32.i386.menu"
expect "summarize: only a child's summary, its failure = the parent's exit" 1 main_finished "$T/s2/v/results-wayland.json" user32.x86_64.edit
expect "compare: a unit without the launcher line does not finish on the gate" 2 cmp_case s2 --require-complete \
    --expect-units "user32.i386.edit"
expect "summarize: only child summaries, exit 1" 1 main_finished "$T/s1/v/results-wayland.json" user32.x86_64.msg
expect "compare: neither main process finishes msg" 2 cmp_case s1 --require-complete \
    --expect-units "win32u.x86_64.win32u user32.x86_64.msg"
expect "compare: the same unit as advisory" 0 cmp_case s1 --require-complete \
    --expect-units "win32u.x86_64.win32u user32.x86_64.msg" --advisory-units "user32.x86_64.msg"
python3 - "$T/s1/s/results-wayland.json" <<'PY'
import json, sys
p = sys.argv[1]; d = json.load(open(p))
d["win32u.x86_64.win32u"]["compositor_ended"] = True
json.dump(d, open(p, "w"))
PY
expect "compare: advisory units do not excuse a required one" 2 cmp_case s1 --require-complete \
    --expect-units "win32u.x86_64.win32u user32.x86_64.msg" --advisory-units "user32.x86_64.msg"

# ---- WAYLAND_DEBUG logs -----------------------------------------------
req() { printf '[1.0] {Default Queue}  -> %s\n' "$*"; }
# parent wl_surface#10; client surfaces #11 (A, x 100) and #12 (B, x 300)
base() {
    req 'wl_compositor#3.create_surface(new id wl_surface#10)'
    req 'wl_compositor#3.create_surface(new id wl_surface#11)'
    req 'wl_compositor#3.create_surface(new id wl_surface#12)'
    req 'wl_subcompositor#4.get_subsurface(new id wl_subsurface#20, wl_surface#11, wl_surface#10)'
    req 'wl_subsurface#20.set_position(100, 0)'
    req 'wl_subcompositor#4.get_subsurface(new id wl_subsurface#21, wl_surface#12, wl_surface#10)'
    req 'wl_subsurface#21.set_position(300, 0)'
}
order_lines() { local i; for i in $(seq "$1"); do printf 'churn-order: 100 300\n'; done; }
churn_out() { printf 'churn: 376 steps, child hidden 179 times; %s presents, 0 present or acquire errors; 12 order rounds\n' "$1"; }

{ base; req 'wl_surface#10.destroy()'; req 'wl_subsurface#20.set_position(5, 5)'; } > "$T/orphan.wl"
expect "wl-stack: set_position on an orphaned subsurface" 3 python3 "$WL_STACK" "$T/orphan.wl" --errors-only
expect "wl-stack: the same with --order" 3 python3 "$WL_STACK" "$T/orphan.wl" --errors-only --order --rounds 12
{ base; req 'wl_subsurface#20.destroy()'; req 'wl_surface#10.destroy()'; req 'wl_subsurface#21.destroy()'; } > "$T/clean-destroy.wl"
expect "wl-stack: destroying an orphaned subsurface is valid" 0 python3 "$WL_STACK" "$T/clean-destroy.wl" --errors-only
numbered() { local i; for i in "$@"; do printf 'churn-order: 100 300 round %s\n' "$i"; done; }
{ base; numbered 1 1 1 1 1 1 1 1 1 1 1 1; } > "$T/rep.wl"
expect "wl-stack: twelve copies of round 1" 1 python3 "$WL_STACK" "$T/rep.wl" --errors-only --order --rounds 12
{ base; numbered 1 2 3 4 5 6 7 8 9 10 11 13; } > "$T/r13.wl"
expect "wl-stack: a round out of range" 1 python3 "$WL_STACK" "$T/r13.wl" --errors-only --order --rounds 12
{ base; numbered 1 2 3 4 5 6 7 8 9 10 11 12; } > "$T/r12.wl"
expect "wl-stack: rounds 1 to 12 once each" 0 python3 "$WL_STACK" "$T/r12.wl" --errors-only --order --rounds 12
{ base; order_lines 12; } > "$T/o12.wl"
expect "wl-stack: 12 of 12 rounds in order" 0 python3 "$WL_STACK" "$T/o12.wl" --errors-only --order --rounds 12
{ base; order_lines 11; } > "$T/o11.wl"
expect "wl-stack: 11 of 12 rounds" 4 python3 "$WL_STACK" "$T/o11.wl" --errors-only --order --rounds 12
{ base; order_lines 5; req 'wl_subsurface#21.place_below(wl_surface#11)'; order_lines 1; } > "$T/owrong.wl"
expect "wl-stack: one round in the wrong order" 1 python3 "$WL_STACK" "$T/owrong.wl" --errors-only --order --rounds 12

# ---- one step's verdict -------------------------------------------------
{ base; req 'wl_surface#12.commit()'; } > "$T/stackB.wl"
{ base; req 'wl_subsurface#21.place_below(wl_surface#11)'; req 'wl_surface#12.commit()'; } > "$T/stackA.wl"
printf 'device lavapipe\n' > "$T/stack.out"
export COMP_END_INCOMPLETE
COMP_END_INCOMPLETE=1
expect "verdict: wrong stack seen, then the compositor ended" 1 zorder_verdict stack s "$T/stack.out" "$T/stackA.wl" 1 1 B
expect "verdict: right stack seen, then the compositor ended" 2 zorder_verdict stack s "$T/stack.out" "$T/stackB.wl" 1 1 B
churn_out 3400 > "$T/churn-ok.out"
{ base; order_lines 4; req 'wl_subsurface#21.place_below(wl_surface#11)'; order_lines 1; } > "$T/churn-wrong.wl"
expect "verdict: wrong popup order, then the compositor ended" 1 zorder_verdict churn c "$T/churn-ok.out" "$T/churn-wrong.wl" 1 1
{ churn_out 3400; printf 'FAIL vkQueuePresentKHR -4\n'; } > "$T/churn-fail.out"
expect "verdict: FAIL line, then the compositor ended" 1 zorder_verdict churn c "$T/churn-fail.out" "$T/o11.wl" 1 1
{ base; order_lines 6; } > "$T/churn-short.wl"
{ churn_out 900; printf 'exit=1\n'; } > "$T/churn-short.out"
expect "verdict: rounds and exit cut short by the end" 2 zorder_verdict churn c "$T/churn-short.out" "$T/churn-short.wl" 1 1
{ base; order_lines 6; req 'wl_surface#10.destroy()'; req 'wl_subsurface#20.set_position(5, 5)'; } > "$T/churn-orphan.wl"
expect "verdict: orphan request, then the compositor ended" 1 zorder_verdict churn c "$T/churn-ok.out" "$T/churn-orphan.wl" 1 1
COMP_END_INCOMPLETE=0
expect "verdict: compositor ended on the gate (KWin)" 1 zorder_verdict churn c "$T/churn-short.out" "$T/churn-short.wl" 1 1
expect "verdict: 11 of 12 rounds with a live compositor" 1 zorder_verdict churn c "$T/churn-ok.out" "$T/o11.wl" 0 1
churn_out 150 > "$T/churn-few.out"
expect "verdict: too few presents" 1 zorder_verdict churn c "$T/churn-few.out" "$T/o12.wl" 0 1
expect "verdict: complete churn run" 0 zorder_verdict churn c "$T/churn-ok.out" "$T/o12.wl" 0 1
expect "verdict: complete stack run" 0 zorder_verdict stack s "$T/stack.out" "$T/stackB.wl" 0 1 B
expect "verdict: baseline only reports" 0 zorder_verdict churn c "$T/churn-fail.out" "$T/orphan.wl" 1 0

echo "selftest: $cases cases, $fails failed"
[ "$fails" = 0 ]
