from order import events

lines = [
    "[ 100.100] {Default Queue} -> wl_subcompositor#4.get_subsurface(new id wl_subsurface#11, wl_surface#10, wl_surface#5)",
    "[101.200] -> wp_viewporter@8.get_viewport(new id wp_viewport@12, wl_surface@10)",
    "wp_viewport@12.set_destination(240, 160)",
    "wl_subsurface#11.set_position(-4, 40)",
    "wl_subsurface#11.place_above(wl_surface#5)",
    "wl_subsurface@11.place_below(wl_surface@7)",
    "0010:trace:d3dkmt:d3dkmt_swapchain_queue_present private",
    "wl_surface#10.attach(wl_buffer#20, 0, 0)",
    "wl_surface#10.commit()",
    "wl_surface@5.commit()",
    "wl_subsurface#11.destroy()",
    "wl_surface#10.attach(nil, 0, 0)",
    "wl_surface#10.destroy()",
    "wl_surface#10.private()",
]
result = list(events(lines))
assert result[0][0] == 100.1
assert [event for _, event in result] == [
    "create sub=11 child=10 parent=5", "viewport=12 surface=10",
    "viewport=12 size=240x160", "sub=11 pos=-4,40", "sub=11 above surface=5",
    "sub=11 below surface=7", "queue_call", "surface=10 attach=wl_buffer#20",
    "surface=10 commit", "surface=5 commit", "sub=11 destroy",
    "surface=10 attach=nil", "surface=10 destroy",
]
