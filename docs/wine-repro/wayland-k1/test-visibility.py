from visibility import timeline

create = ":wgl:create_opengl_swapchain Created external swapchain private/0x2"
free = ":wgl:free_opengl_swapchain swapchain private/0x2 local 0x9"
queue = ":d3dkmt:d3dkmt_swapchain_queue_present local 0x3"
release = ":d3dkmt:d3dkmt_swapchain_release_image local 0x4"
result = list(timeline([
    "wl_surface#5.attach(nil, 0, 0)", create, queue, release,
    "wl_surface#8.attach(nil, 0, 0)", "wl_surface#5.commit()", "wl_surface#8.commit()",
    "wl_surface@8.attach(wl_buffer@7, 0, 0)", "wl_surface@8.commit()", queue, release, free,
]))
assert result == [
    "create_chain=1", "queue=1", "release=1", "surface=8 attach=nil", "surface=8 commit",
    "surface=8 attach=wl_buffer@7", "surface=8 commit", "queue=2", "release=2", "free_chain=1",
    "creates=1 queues=2 releases=2 unmatched_creates=0",
]
assert list(timeline([create, free, create, free]))[:4] == [
    "create_chain=1", "free_chain=1", "create_chain=2", "free_chain=2"]
assert list(timeline([queue, release]))[-1] == "incomplete_markers"
