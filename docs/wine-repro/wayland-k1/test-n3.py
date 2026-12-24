from n3 import timeline

queue = b"00:trace:d3dkmt:d3dkmt_swapchain_queue_present args"
log = [queue, b"K1N3 sample green", b"K1N3 step 2", b"trace:win:begin_handoff K1N3 hold",
       b"trace:win:check_remote_handoffs K1N3 timer detach", b"K1N3 sample quiet",
       b"K1N3 step 3", b"K1N3 sample late", b"K1N3 step 4", queue, b"K1N3 sample blue",
       b"K1N3 hold"]
ok, text = timeline(log, False)
assert ok and "quiet_holds=1 quiet_expiries=1" in text
assert not timeline(log, True)[0]
assert not timeline(log[1:], False)[0]
assert not timeline(log[:5] + [queue] + log[5:], False)[0]
assert not timeline(log[:6] + log[7:], False)[0]
assert timeline([b"trace:wgl:swapchain_presenter_thread swapchain presenter window 123"] + log, True)[0]
