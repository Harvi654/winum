# Input, text and waits

[Guide](README.md) · [Window relationships](windows.md) · [Experiment template](evidence.md)

## A key changes focus but the drawing stays unchanged

Follow the physical transition, queued message, target thread, focus,
accelerator or application handling, character translation and final command.
An application can consume a key before dispatch. Multiple queue inspections
can refer to one press. A focus change between down and up can be normal.

Use [Keyboard Input](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-keyboard-input)
and [GetGUIThreadInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getguithreadinfo)
to design the probe. Compare Delete, keypad Delete with Num Lock off,
Backspace and a printable control. Record modifiers and layout. With a
selected synthetic line compare Delete with the menu command and the
typed command. Check that the line disappears and focus recovers.
A passing translation probe alone cannot establish that the command ran.

## A moving prompt makes the cursor stutter

Hold the drawing, pointer path and DYNMODE constant. Alternate DYNPROMPT
off and on. Compare DIM before and after hovering geometry with DIMLINEAR.
Separate input arrival rate, intervals between dispatches, time inside
handlers, text layout and visible updates. Report the sample count and
p95 in milliseconds. Wall time inside a call includes any nested waits.

Use [EM_GETLINE](https://learn.microsoft.com/en-us/windows/win32/controls/em-getline)
to check returned lengths and [EM_SETRECTNP](https://learn.microsoft.com/en-us/windows/win32/controls/em-setrectnp)
to vary formatting width independently of repaint. Fix font, DPI, margins,
wrapping style and measured glyph advances. Test just below, at and above
a wrap boundary. A faster layout still needs separate checks for line
breaks, selection and caret placement.

## A window takes a long time to close

[SendMessage](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage)
can keep a caller waiting for another thread. Correlate send, pickup,
reply, destruction and last driver activity with a common clock. Label
processes and threads with local aliases. Compare a fast and a slow run.
An early pickup and late reply directs the next probe to the receiver.
The last logged function alone cannot identify the cause of the gap.
During a cross-thread SendMessage wait the sender can service incoming
nonqueued messages. Record nested calls and check for SMTO_BLOCK when
SendMessageTimeout is used.

A cross-thread parent/child relationship can implicitly attach input
queues, even across processes. Check the [input queue explanation](https://devblogs.microsoft.com/oldnewthing/20130607-00/?p=4143)
and [AttachThreadInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-attachthreadinput).
Map HWNDs to GUI threads and compare with a detached top-level control.
A stalled WebView could affect its host through shared input. Confirm the
relationship and blocked operation before attributing a hang to it.

Keep a hang during editing separate from a delay after Close. Record
unfinished runs, timeouts and manual interrupts. A successful retry leaves
an unexplained hang open.
