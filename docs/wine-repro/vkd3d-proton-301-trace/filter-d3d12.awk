# SPDX-License-Identifier: MIT
# Usage: awk -v after=LINE [-v indices='1212|168|252'] -f thisfile log log log
# Pass 1 picks the draw. Pass 2 collects command list state and keys.
# Pass 3 searches only API records with explicit matching keys.
function field(label, line,    token) {
    if (!match(line, "(^|[ ,])" label " [^ ,]+")) return ""
    token = substr(line, RSTART, RLENGTH)
    sub(/^.* /, "", token)
    sub(/[.\r]+$/, "", token)
    return tolower(token)
}
function hexkey(s) {
    sub(/^0x/, "", s)
    sub(/^0+/, "", s)
    return s ~ /^[0-9a-f]+$/ ? s : ""
}
function emit(msg) { print FNR ":" msg }
FNR == 1 { ++pass }
pass == 1 && /:d3d12_command_list_Reset:/ {
    reset[field("iface", $0)] = FNR
}
pass == 1 && !draw && FNR > after && /:d3d12_command_list_DrawIndexedInstanced:/ &&
    field("instance_count", $0) == "26" &&
    (indices == "" || field("index_count_per_instance", $0) ~ ("^(" indices ")$")) {
    list = field("iface", $0)
    if (list == "") next
    draw = FNR
    start = reset[list]
    print "# draw line=" draw " command_list=" list " last_reset_line=" (start ? start : "not-logged")
    emit($0)
    print "# preceding state on that list (up to 140 lines, latest retained)"
}
pass == 2 && draw && FNR >= start && FNR < draw &&
    /:d3d12_command_list_(Reset|SetGraphicsRoot[a-zA-Z0-9_]*|SetDescriptorHeaps|IASetVertexBuffers|SetPipelineState):/ &&
    field("iface", $0) == list {
    state[++count % 140] = FNR ":" $0
    key = hexkey(field("base_descriptor", $0))
    if (key != "") tables[key] = 1
    key = hexkey(field("address", $0))
    if (key != "") addresses[key] = 1
}
pass == 2 && draw && FNR == draw {
    if (count > 140) print "# omitted older command-state lines=" count - 140
    for (i = (count > 140 ? count - 139 : 1); i <= count; ++i) print state[i % 140]
    print "# exact logged handle/VA candidates (up to 80 lines)"
}
pass == 3 && draw && FNR < draw && /:d3d12_device_CopyDescriptorsSimple[a-zA-Z0-9_]*:/ {
    key = hexkey(field("dst_descriptor_range_offset", $0))
    if (key != "" && key in tables) {
        key = hexkey(field("src_descriptor_range_offset", $0))
        if (key != "") copied[key] = 1
        if (++matches <= 80) emit($0)
    }
}
pass == 3 && draw && FNR < draw && /:d3d12_device_Create(ShaderResourceView|ConstantBufferView)[a-zA-Z0-9_]*:/ {
    key = hexkey(field("descriptor", $0))
    va = hexkey(field("address", $0))
    if ((key != "" && key in tables) || (va != "" && va in addresses)) {
        if (++matches <= 80) emit($0)
    }
    # The source CPU slot may be written before the copy. A matching source
    # requires a second exact-slot query after the candidate copy is known.
}
pass == 3 && draw && FNR < draw && /:d3d12_device_Create(Placed|Committed)Resource[0-9]*:/ {
    va = hexkey(field("address", $0))
    if (va != "" && va in addresses && ++matches <= 80) emit($0)
}
END {
    if (pass != 3 || !draw) {
        print "# No matching draw. Supply the same log three times and check the marker and filters."
        exit 1
    }
    if (matches > 80) print "# omitted additional exact candidates=" matches - 80
    if (!matches) print "# no exact logged candidates"
    for (key in copied) {
        if (++copy_count <= 16) print "# candidate source CPU descriptor from exact copy: 0x" key
    }
    print "# CPU handles and GPU handles can differ; exact matches are candidates, not binding proof."
    print "# Stock TRACE omits SRV/CBV descriptor fields and the resource result, VA and size in creation calls."
}
