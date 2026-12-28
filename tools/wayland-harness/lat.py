# lat.py LOG : frames the remote GL child queued, presented by the owner, lost
import sys, re
q = {}; lat = []; fail = queued = 0
for l in open(sys.argv[1], errors='replace'):
    if 'Failed to acquire swapchain image' in l: fail += 1; continue
    m = re.match(r'([\d.]+):\w+:\w+:trace:d3dkmt:d3dkmt_swapchain_queue_present local \S+ index (\S+)', l)
    if m: queued += 1; q.setdefault(m.group(2), []).append(float(m.group(1))); continue
    m = re.match(r'([\d.]+):\w+:\w+:trace:wgl:present_opengl_swapchain toplevel \S+ global \S+ index (\S+)', l)
    if m and q.get(m.group(2)): lat.append(float(m.group(1)) - q[m.group(2)].pop(0))
lat.sort()
print(f"drawn={queued + fail} lost={fail} presented={len(lat)}" +
      (f" latency median={lat[len(lat)//2]*1000:.0f}ms p90={lat[len(lat)*9//10]*1000:.0f}ms max={lat[-1]*1000:.0f}ms" if lat else ""))
