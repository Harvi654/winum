# Combined trial for AutoCAD Start

Trial only on the 144ea4e collection. The series here specifies the order
of the Wayland changes. The collection supplies the first entry. The
test-remote-clip workflow extracts the second from e01445d and checks its
hash. Both L2 sides include remote order. Only the candidate and package
add the third entry from the parent directory and the fourth from here.
The collection's cursor v4 stays after these entries.

Remote order selects a drawable on first present. Its update returns
before the local clipping calculation. The trial also computes bounds
for that path before locking, stores the clip for selection and uses the
existing transparent container to hide a disjoint remote drawable.
Revealing a tab retains its image. This differs intentionally from the
local test's disjoint restore. Validate the remote behavior separately.

Use the remote-clip-wine artifact only after checking CI. The Weston
comparison still covers local GL only. On physical KDE compare against
e01445d with both ANGLE GL and WebView2 EmulateModeset enabled. With
trace+clientclip, count remote bounds visible, empty and unavailable
and actual viewport crop and reset transitions. Crops count changes,
not frames. Check first open, Start and back to the drawing, the lower
strip, Esc during crossing selection and normal close. Report durations
separately. Do not infer the cause of an input pause from the pixels.
