# Original, AI-assisted (Claude), LGPL-2.1-or-later.
# Verdict of one step of scripts/test-wayland-zorder.sh, kept apart so that
# scripts/selftest-zorder-gate.sh can check it on synthetic logs.
#
# zorder_verdict KIND NAME OUT WL ENDED CHECK [EXPECTED]
#   KIND      stack (present-stack-vk auto) or churn (present-churn-vk)
#   OUT, WL   the program's stdout and its WAYLAND_DEBUG stream (with the
#             "churn-order:" lines of present-churn-vk)
#   ENDED     1 when the compositor was gone at the end of the step
#   CHECK     0 = only report (baseline), 1 = judge
#   EXPECTED  stack only: A or B, the child that must be on top
# Environment: WL_STACK (path of wl-stack.py), COMP_END_INCOMPLETE (1 = a
# compositor that ended makes the unobserved rest incomplete instead of
# failing, for the advisory Weston step), CHURN_ROUNDS (default 12),
# CHURN_MIN_PRESENTS (default 200).
# Prints "NAME: ..." lines; returns 0 pass, 1 fail, 2 incomplete.
#
# A failure observed before the compositor ended stays a failure: a FAIL
# line of the program, a wrong stack or popup order, an order check without
# a single pair, an invalid request or a protocol error. Only what the end
# left unobserved (a missing frame of B, missing order rounds, too few
# presents, the program's exit status) becomes incomplete.
zorder_verdict() {
    local kind="$1" name="$2" out="$3" wl="$4" ended="$5" check="$6" exp="${7:-}"
    local ws presents
    tr -d '\r' < "$out" | grep -E '^(device|child B|churn|FAIL|exit=)' | sed "s/^/$name: /"
    if [ "$kind" = stack ]; then
        python3 "$WL_STACK" "$wl" ${exp:+--expect "$exp"} | sed "s/^/$name: /"
    else
        python3 "$WL_STACK" "$wl" --errors-only --order --rounds "${CHURN_ROUNDS:-12}" | tail -7 | sed "s/^/$name: /"
    fi
    ws=${PIPESTATUS[0]}
    echo "$name: wl-stack exit $ws"
    [ "$check" = 1 ] || return 0

    if grep -q '^FAIL' "$out"; then echo "$name: FAILED (the program reported a failure)"; return 1; fi
    case "$ws" in 1|3) echo "$name: FAILED (wl-stack exit $ws)"; return 1 ;; esac
    if [ "$ended" = 1 ]; then
        if [ "${COMP_END_INCOMPLETE:-0}" = 1 ]; then
            echo "$name: INCOMPLETE: the compositor ended; no failure was observed before it"
            return 2
        fi
        echo "$name: FAILED (no compositor at the end)"; return 1
    fi
    if grep -q '^exit=' "$out"; then echo "$name: FAILED (the program did not end normally)"; return 1; fi
    if [ "$ws" != 0 ]; then echo "$name: FAILED (wl-stack exit $ws)"; return 1; fi
    if [ "$kind" = churn ]; then
        presents=$(tr -d '\r' < "$out" | sed -n 's/.* \([0-9][0-9]*\) presents,.*/\1/p' | tail -1)
        if [ "${presents:-0}" -lt "${CHURN_MIN_PRESENTS:-200}" ]; then
            echo "$name: FAILED (only ${presents:-0} presents, fewer than ${CHURN_MIN_PRESENTS:-200})"; return 1
        fi
    fi
    return 0
}
