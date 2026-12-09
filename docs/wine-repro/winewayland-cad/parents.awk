# Prints AutoCAD's DirectX view windows and the hidden #c0ba windows with
# their parent chains from a WINEDEBUG=trace+win log (window titles are
# not printed). Usage: awk -F: -f parents.awk LOG
# Original, AI-assisted (Claude), LGPL-2.1-or-later.
/trace:win:NtUserCreateWindowEx ex_style/ {
    p = $0; sub(/.*parent /, "", p); sub(/,.*/, "", p)
    c = $0; sub(/.*, class /, "", c); sub(/, ansi.*/, "", c)
    st = $0; sub(/.*, style /, "", st); sub(/,.*/, "", st)
    sp[$2]++; stk[$2, sp[$2]] = p " " st " " c
}
/trace:win:NtUserCreateWindowEx created window/ {
    h = $0; sub(/.*created window /, "", h)
    if (sp[$2] > 0) { info[h] = stk[$2, sp[$2]]; sp[$2]-- }
}
END {
    for (h in info) {
        if (info[h] !~ /ACADDM|#c0b[ac]/) continue
        q = h; line = ""
        for (d = 0; d < 5 && (q in info); d++) {
            split(info[q], x, " ")
            line = line (d ? "  in " : "") q " (" x[2] " " substr(x[3], 1, 40) ")"
            q = x[1]
        }
        print line
    }
}
