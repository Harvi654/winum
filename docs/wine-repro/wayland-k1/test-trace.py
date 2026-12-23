"""Run from this directory with python3 -B test-trace.py."""
from trace import counts

values = counts([
    b"0010:trace:wgl:color_format_from_pfd format type 8235 bits 8/8/8/0",
    b"0010:trace:wgl:color_format_from_pfd format type 8235 bits 8/8/8/0",
    b"0010:trace:wgl:depth_format_from_pfd format bits 8/24",
    b"0010:trace:wgl:create_framebuffer drawable abcd/1 created color buffer 0x8ce0/9, (240,160)",
    b"0010:trace:wgl:create_framebuffer drawable abcd/1 created color buffer 0x8ce1/10, (240,160)",
    b"0010:err:wgl:create_framebuffer glCheckFramebufferStatus returned 0x8cd6",
    b"0010:trace:wgl:color_format_from_pfd format type 8235 bits private",
    b"wl_subsurface@2.place_above(wl_surface@1)",
    b"wl_subsurface#2.place_above(wl_surface#1)",
])
assert values["fb_child"] == values["rgba[8/8/8/0]_count"] == 2
assert values["fb_error"] == values["fb_status[0x8cd6]_count"] == 1
assert values["slot[0x8ce0]_count"] == values["slot[0x8ce1]_count"] == 1
assert values["stencil_depth[8/24]_count"] == 1
assert values["sub_placement"] == 2 and not values["try_remote"]
assert "private" not in str(values) and "abcd" not in str(values)

unsupported = counts([
    b"0010:fixme:wgl:color_format_from_pfd Unsupported format type 8235 bits 10/10/10/0",
    b"0010:trace:wgl:color_format_from_pfd format type 8235 bits 10/10/10/0",
])
assert unsupported["unsupported_color"] == unsupported["rgba[10/10/10/0]_count"] == 1
assert values["unsupported_color"] == 0
