# SPDX-License-Identifier: MIT
# Input is grep -nF 'winum-il:' from the Inventor log.
# after is a line number in the original log.
{
    line = $0 + 0
    start = index($0, "winum-il: pso=")
    if (!start) next
    split(substr($0, start), fields, /[[:space:]]+/)
    pso = fields[2]
    action = fields[3]

    if (action == "begin") {
        slots = tolower(fields[5])
        sub(/^slots=/, "", slots)
        per_instance = fields[6]
        sub(/^per_instance=/, "", per_instance)
        count[pso] = 0
        summary[pso] = $0
        interesting[pso] = (per_instance + 0 > 0) || slots !~ /^(0|0x[1248]0*)$/
    }
    if (action != "draw" && count[pso] < 128) {
        count[pso]++
        block[pso, count[pso]] = $0
    }

    if (!hit && line > after && action == "draw" &&
            $0 ~ / indices=1212 instances=26 /) {
        hit = 1
        print "# first 1212-index, 26-instance draw after marker"
        print $0
        print "# latest recorded input layout for its pipeline " pso
        for (i = 1; i <= count[pso]; ++i) print block[pso, i]
        if (!count[pso]) print "# creation metadata missing for this PSO"
    }
}
END {
    if (!hit) print "# no matching 1212-index, 26-instance draw after marker"
    print "# candidate PSOs with multiple input slots or per-instance input"
    for (pso in interesting)
        if (interesting[pso]) {
            candidates++
            if (candidates <= 64) print summary[pso]
        }
    if (candidates > 64) print "# additional candidate PSOs omitted: " candidates - 64
}
