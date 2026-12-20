# AI-assisted (Codex), original code. LGPL-2.1-or-later.
# Check the experimental input, without assuming the resulting frame geometry.
/^case=/ { split($1, a, "="); sub(/\r$/, "", a[2]); kind=a[2] }
/^phase=/ {
    split($1, a, "=")
    seen[kind,a[2]]++
    rows++
    if ($3 != "monitor=0,0,1920,1080" || $4 != "work=0,0,1920,1040" || $5 != "spi=0,0,1920,1040") bad++
    if (($1 == "phase=maximize" || $1 == "phase=again") && $2 != "zoom=1") bad++
}
END {
    split("normal maximize restore again", phases)
    for (i in phases)
        if (seen["standard",phases[i]] != 1 || seen["work-client",phases[i]] != 1) bad++
    if (rows != 8 || bad) { print "work_area_check=failed"; exit 1 }
    print "work_area_check=ok"
}
