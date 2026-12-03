# SPDX-License-Identifier: MIT
# Input is grep -nF of the three diagnostic prefixes.
# after is an original log line number.
{
    line = $0 + 0
    start = index($0, "winum-feat: ")
    if (start) {
        key = substr($0, start)
        if (!seen[key]++ && ++features <= 160)
            feature[features] = $0
        next
    }

    start = index($0, "winum-il: pso=")
    if (!start) start = index($0, "winum-sig: pso=")
    if (!start || hit) next

    split(substr($0, start), fields, /[[:space:]]+/)
    pso = fields[2]
    action = fields[3]
    if (action == "begin") count[pso] = 0

    if (action == "draw") {
        if (line > after && $0 ~ / indices=1212 instances=26 /) {
            hit = 1
            print "# first 1212-index, 26-instance draw after marker"
            print $0
            print "# layout and signature for its pipeline " pso
            for (i = 1; i <= count[pso]; ++i) print rows[pso, i]
            if (!count[pso]) print "# pipeline metadata missing"
        }
        next
    }
    if (count[pso] < 128) {
        count[pso]++
        rows[pso, count[pso]] = $0
    }
}
END {
    if (!hit) print "# no matching 1212-index, 26-instance draw after marker"
    print "# distinct feature requests and responses"
    for (i = 1; i <= features && i <= 160; ++i) print feature[i]
    if (features > 160) print "# additional distinct feature records omitted: " features - 160
}
