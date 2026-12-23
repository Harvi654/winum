from restack import summarize
queue = ":d3dkmt:d3dkmt_swapchain_queue_present"
release = ":d3dkmt:d3dkmt_swapchain_release_image"
prefix = [
    ":wgl:get_window_unused_drawable Window private toplevel belongs to another process, presenting remotely",
    "wl_subcompositor#4.get_subsurface(new id wl_subsurface#11, wl_surface#10, wl_surface#5)",
    queue, release, "wl_subsurface#11.place_above(wl_surface#5)",
]
suffix = [queue, release, queue, release]
result = list(summarize(prefix + ["wl_surface#5.commit()"] + suffix))
assert result == ["b01_calls=1 queue=3 release=3", "create sub=11 child=10 parent=5",
                  "sub=11 above surface=5", "parent_commit=5", "pending_parents=0"]
assert list(summarize(prefix + ["wl_surface#6.commit()"] + suffix))[-1] == "pending_parents=1"
assert list(summarize(prefix + ["wl_surface#5.destroy()"] + suffix))[-1] == "window=ambiguous"
assert list(summarize(prefix))[-1] == "window=ambiguous"
