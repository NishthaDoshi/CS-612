# Assignment 0 — Mini Report: Challenges Faced

**Nishtha Doshi**
CS 612: Computer Systems, IIT Gandhinagar

Most of the difficulty I ran into on this assignment wasn't with the linked-list
logic itself, but with getting the toolchain to behave correctly on macOS. Two
issues in particular cost a lot of debugging time, and both turned out to be
macOS-specific, not bugs in `list.c`.

## 1. `./ltest` appeared to hang / produce no output

When I ran `./ltest -f traces/trace-04-remove.cmd -v 3`, nothing printed at
all — not even the first `cmd>` prompt — and the process seemed to hang
indefinitely.

My first assumption was an infinite loop in one of my own functions (most
likely `list_remove_head`/`list_remove_tail`, since those were newest at the
time). To rule that out I worked through this checklist:

- Reran with `< /dev/null` to eliminate the possibility that `ltest` was
  blocked waiting on stdin.
- Checked `echo $?` immediately after the run to see if it had actually
  crashed rather than hung (a segfault or abort can look like "no output" if
  stdout was buffered and never flushed before the crash).
- Used `ps aux | grep ltest` from a second terminal to confirm whether the
  process was truly alive and spinning, or had never started.

**Root cause:** it wasn't a code bug at all. `spctl --assess --type execute -v
./ltest` showed the binary was being **rejected by Gatekeeper**, and the
process was eventually being killed outright (`zsh: killed`) rather than
looping forever — the long silence beforehand was macOS quietly deciding
whether to trust a freshly compiled, unsigned local binary.

**Fix:** clear the quarantine attribute and ad-hoc sign the binary so
Gatekeeper stops blocking locally built executables:

```bash
xattr -dr com.apple.quarantine .
make clean && make
codesign --force --deep --sign - ./ltest
spctl --assess --type execute -v ./ltest   # now reports accepted
```

After this, `./ltest` ran immediately and normally, with no changes to
`list.c` required.

## 2. Suspecting `make test` was swallowing output

At one point a test run produced far less output than expected, and I
suspected the `Makefile` or `helper.mk` might be redirecting the `test:`
target's output to `/dev/null` or a log file, hiding real error messages.

**How I checked:** searched `Makefile` and `helper.mk` for the `test:` rule
and any `>` / `>>` redirection, and also compared running the trace directly
through `./ltest -f traces/... -v 3` against going through `make test`, to
see whether the two produced different amounts of output.

**Resolution:** this turned out to be the same underlying Gatekeeper issue as
above — a half-blocked binary produces sparse, delayed, or missing output
that looks like a logging/redirection problem but isn't one. Once the
quarantine flag was cleared and the binary was re-signed, `make test` showed
full verbose output as expected, matching direct `./ltest` runs.

## Takeaway

Both issues had the same root cause and the same fix: macOS Gatekeeper
quarantines freshly compiled, unsigned binaries and can silently delay or
kill them, which is very easy to misread as an infinite loop, a hang on
stdin, or output being swallowed by the build system. The general lesson —
before assuming a hang or missing output is a bug in your own code, check
whether the OS is the one interfering (`spctl --assess`, `xattr -l`, process
state via `ps`) — is one I'll carry into later assignments on this machine.
