"""Same-process signal candidates during a receiver wait. Keep handles local."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict, deque
import re

signals = {'NtSetEvent', 'NtPulseEvent', 'NtReleaseSemaphore', 'NtReleaseMutant',
           'NtSignalAndWaitForSingleObject'}
waits = {'NtWaitForSingleObject', 'NtWaitForMultipleObjects'}
handle = re.compile(r'(?:handle|signal) (0x[0-9a-fA-F]+),')


class PeerWindow:
    def __init__(self, data):
        match = handle.match(data)
        self.target = int(match[1],16) if match else None
        self.open = defaultdict(list)
        self.stats = defaultdict(Counter)
        self.calls = deque(maxlen=3)
        self.matches = 0

    def observe(self, tid, fn, data, now):
        if fn in signals:
            match = handle.match(data)
            if match and int(match[1],16) == self.target:
                self.matches += 1
                self.calls.append((now,fn,tid,self.stats[tid].copy()))
        elif fn in waits:
            stack = self.open[tid,fn]
            if data.startswith(('handle ', 'type ')):
                stack.append(now)
            elif stack and (m := re.fullmatch(r'-> ((?:0x)?[0-9a-f]+)',data)):
                elapsed = now-stack.pop()
                stats = self.stats[tid]
                stats['paired'] += 1
                stats['timeouts'] += int(m[1],16) == 0x102
                stats['last'] = now
                stats['max'] = max(stats['max'],elapsed)

    def summary(self, end):
        if self.target is None:
            return
        print(f'  peer_signal_candidates={self.matches} peer_wait_threads={len(self.stats)} '
              f'peer_timeouts={sum(s["timeouts"] for s in self.stats.values())}')
        for now,fn,tid,stats in self.calls:
            gap = now-stats['last'] if stats['paired'] else '?'
            print(f'  signal={fn} before_return_ms={end-now} prior_waits={stats["paired"]} '
                  f'timeouts={stats["timeouts"]} longest_ms={stats["max"]} last_to_signal_ms={gap}')
