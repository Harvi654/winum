# Owner GL frame handoff experiment

Increment after the Cancel trial on 144ea4e. See the patch page for
measurements and limitations. The dedicated test-remote-handoff workflow
builds the paired suites with only this delta, plus a separate instrumented
package for physical KDE observation. No normal series change.

Keep the mapping on cache entry for a visible remote child. When the same
surface presents again it takes over without a detach. Selection of another
client continues to evict the previous one in the driver. The system timer
is a fallback for an abandoned frame. It never waits for a new frame.

Run 50543201010 passed the paired comparison with the limitations on
the patch page. The KDE desktop trial had zero visible flashes in seven
Opens, down from three. See docs/patches/win32u-remote-frame-handoff.md.

Still needed are resize and process exit under churn, review of timer
lifetime and independent cross review. Do not promote.
