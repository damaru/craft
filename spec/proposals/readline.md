# Proposal: `std/readline` — interactive line editing, history, completion and masking

Status: **Implemented**. Port of `antirez/linenoise` as a standard-library module.
Amends/relates: `spec/stdlib.md` (new module row), `spec/lib/readline.md` (target module spec once adopted), `spec/bindings.md` (terminal binding family `sc_term_*`), `compiler/std/readline.craft`.

Tier: 2 (the editor and history allocate `String`, `Vec(String)`; no allocator in the line-character state machine). Interactive editing is **binding-backed** by a terminal binding family `sc_term_*` and the target capability `HAS_TERM`; importing the module is never E214, while calling an interactive operation without that capability or binding is E214 at the call. A non-terminal fallback reads one line from `std/io.Stdin` without raw-mode editing.
Depends on: `std/str` (`String`), `std/vec` (`Vec`), `std/io` (`Stdin`, `Stdout`), `std/rw` (`IoErr`, `Writer`), `std/error` (`Error`), `std/fs` (`File` for history files), `std/target` (`HAS_TERM`), `std/utf8` (UTF-8 boundary handling)
Replaces: `antirez/linenoise` (`linenoise`, `linenoiseEdit*`, `linenoiseHistory*`, completion/hints callbacks, mask mode)

## 2. Purpose and scope

`std/readline` ports the single-file C line-editing library **linenoise** into safe Craft while retaining its small, terminal-focused feature set: prompt editing on a terminal, Emacs-style cursor movement, history navigation, filename/application completion, inline hints, masked input, multi-line editing, and a non-blocking editor state machine for event loops.

The implementation keeps the terminal state machine **safe Craft**; only the thin terminal binding (`sc_term_*`) crosses the C boundary. The module does not use a global editor or a global history table: an `Editor` owns its editing state, and a `History` is an explicit value. Convenience functions create a temporary editor for one line.

Not in scope: full GNU Readline compatibility (vi mode, macros, programmable keymaps, syntax highlighting, persistent state beyond a history file), tab-completion of paths (callers provide completions), terminal emulator escape-sequence completeness, line wrapping algorithms beyond terminal column folding, and editing over non-terminal streams.

## 3. Import

```
use readline = include(std/readline.craft);
```

In scope under `readline`: `Editor`, `History`, `CompletionList`, `Hint`, `ReadlineErr`, `ReadlineErrKind`, `FeedResult`, and the functions below. `readline` is not a prelude name.

## 4. Types

```
pub enum ReadlineErrKind {
    Io,
    Unsupported,
    Cancelled,
    Closed,
}
pub struct ReadlineErr { pub kind: ReadlineErrKind, pub io: Option(rw.IoErr) }
pub struct History { /* private: Vec(String), max_len, ... */ }
pub struct CompletionList { /* private: Vec(String) */ }
pub struct Hint { pub text: String, pub color: Option(u8), pub bold: bool }
pub struct Editor { /* private editing state, options, history reference/owner */ }
pub enum FeedResult { Pending, Line(String), Interrupted, Eof }
```

- `History`: an owner (`Drop` through `Vec(String)`); not `Copy`; `Send`, `Sync`. Its entries are owned `String`s; `max_len == 0` disables history retention. The default maximum is `100`.
- `CompletionList`: an owner of candidate strings; not `Copy`; `Send`, `Sync`. `add` appends a candidate; the editor reads candidates in insertion order.
- `Hint`: an owned inline display string with optional ANSI color code (`0..=255`, or `None` for the terminal default) and bold flag. It is never part of the returned line and is dropped after the refresh.
- `Editor`: an owner of editing state and options; not `Copy`; `Send`/`Sync` when its callback function values are, with no interior mutability. It borrows or owns a `History` as described in §6.1. `Drop` calls `stop()` if a non-blocking edit session is active, restoring the terminal before releasing buffers.
- `ReadlineErr`: a plain error value with `Error` protocol implementation. `Io` carries the underlying `rw.IoErr` when present; `Unsupported` means no terminal binding/TTY capability; `Cancelled` means Ctrl-C, a cancellation point, or an explicit stop. `Closed` means the input stream ended before a line.
- `FeedResult`: the non-blocking result of one `Editor.feed` call: `Pending` (no complete line yet), `Line(String)` (the line is complete), `Interrupted` (Ctrl-C or cancellation), or `Eof` (EOF/Ctrl-D on an empty line).

## 5. Protocols

None declared. `ReadlineErr` implements `error.Error`:

```
pub fn ReadlineErr.message(a: lifetime, self: ref(a, ReadlineErr)) -> str(a);
implement error.Error(ReadlineErr) {
    const message = ReadlineErr.message;
}
```

Callback types are ordinary Craft function values (no captures unless the caller uses a non-escaping closure in a synchronous call):

```
pub fn Editor.set_completer(self: ^Editor, cb: (str, ^CompletionList) -> void);
pub fn Editor.set_hinter(self: ^Editor, cb: (str) -> Option(Hint));
```

`set_completer` receives the bytes before the cursor as the completion prefix and fills a `CompletionList`; `set_hinter` receives the same prefix and returns an optional display-only suffix. The encoder/free-hints callback pair of linenoise is replaced by owned `Hint` and `String` values, so no free callback exists.

## 6. Functions and methods

All interactive operations are non-blocking except `readline` and `Editor.readline`. `start`/`feed`/`stop` never block longer than the terminal binding's readiness wait; the blocking form waits until a complete line, EOF, cancellation, or an I/O error.

### 6.1 Editor construction and options

```
pub fn Editor.new() -> Editor;
pub fn Editor.with_history(self: ^Editor, history: ^History);
pub fn Editor.own_history(self: ^Editor, history: History);
pub fn Editor.prompt(self: ^Editor, prompt: str);
pub fn Editor.set_multiline(self: ^Editor, enabled: bool);
pub fn Editor.set_mask(self: ^Editor, enabled: bool);
pub fn Editor.set_max_len(self: ^Editor, max_len: usize);
pub fn Editor.set_completer(self: ^Editor, cb: (str, ^CompletionList) -> void);
pub fn Editor.set_hinter(self: ^Editor, cb: (str) -> Option(Hint));
pub fn Editor.is_tty(self: &Editor) -> bool;
```

- `Editor.new()` creates an editor with an empty internal history (maximum length 100), multiline off, mask off, and no callbacks.
- `with_history` borrows a caller-owned history; the lifetime is not encoded in the public type, so the caller keeps the history alive while the editor is used. `own_history` moves a history into the editor. A later `with_history`/`own_history` replaces the previous history binding.
- `prompt` is displayed at the start of every refresh; it is not included in the returned line. It may contain UTF-8; its display width is measured in terminal columns, with ANSI escapes counted as zero-width.
- `set_multiline(true)` enables linenoise-style multi-line editing and folding; `set_mask(true)` echoes a mask character (`*`) for each UTF-8 scalar and suppresses hints and completion display, while the returned line contains the original bytes and history still records the original line unless the caller avoids adding it. Mask mode is toggled by `Editor.set_mask` (the C `linenoiseMaskModeEnable`/`Disable` pair).
- `set_max_len(0)` means no limit; a nonzero limit bounds the editable byte length. Inserting beyond the limit is ignored and rings no audible bell by default.
- `is_tty()` reports whether the editor's terminal is interactive.

### 6.2 Blocking and non-blocking editing

```
pub fn readline(prompt: str) -> Result(Option(String), ReadlineErr);
pub fn readline_with(editor: ^Editor, prompt: str) -> Result(Option(String), ReadlineErr);
pub fn Editor.readline(self: ^Editor) -> Result(Option(String), ReadlineErr);
pub fn Editor.start(self: ^Editor) -> Result(void, ReadlineErr);
pub fn Editor.feed(self: ^Editor) -> Result(FeedResult, ReadlineErr);
pub fn Editor.stop(self: ^Editor);
pub fn Editor.hide(self: ^Editor) -> Result(void, ReadlineErr);
pub fn Editor.show(self: ^Editor) -> Result(void, ReadlineErr);
pub fn Editor.clear_screen(self: ^Editor) -> Result(void, ReadlineErr);
pub fn Editor.print_key_codes(self: ^Editor) -> Result(void, ReadlineErr);
```

- `readline(prompt)` creates an editor with no history, calls `start`/`feed` until a result, and always stops/releases it. `readline_with(editor, prompt)` sets the prompt on the caller's editor and returns the same result. `Editor.readline()` uses the editor's configured prompt.
- Return values: `Ok(Some(line))` is a completed line with the trailing newline removed; `Ok(None)` is EOF (Ctrl-D on an empty line, or input stream closed) with no line; `Err(ReadlineErr)` reports terminal/binding failure (`Io`/`Unsupported`), Ctrl-C/cancellation (`Cancelled`), or closed input before a line where applicable. The raw terminal is restored before returning in every case.
- **Terminal mode.** On a TTY the blocking call enters raw/cbreak mode, disables echo and canonical line input, installs the key reader, and restores the previous terminal attributes on every exit path, including errors, cancellation, and `Editor.stop`. On non-TTY input, interactive editing is skipped: `readline` reads one line from `std/io.Stdin` (up to `\n`, stripping a preceding `\r`) and returns it, or `Ok(None)` at EOF; callbacks/hints/mask are not invoked. `Editor.start` on a non-TTY returns `Err(ReadlineErr.Unsupported)` unless a caller used the blocking `readline`.
- **`start`/`feed`/`stop`.** `start` prepares the terminal and draws the prompt. `feed` reads one readiness event (or one buffered key batch) without blocking indefinitely, handles it, redraws as needed, and returns `Pending`, `Line(String)`, `Interrupted`, or `Eof`. On `Line`/`Interrupted`/`Eof`, the terminal is left in its normal mode and the edit session is ended; the caller must still call `stop` to release any pending state (idempotent). `stop` restores the terminal and is safe to call when no session is active.
- **`hide`/`show`** erase and redraw the current edit line (used by callers that need to print output while editing); they are no-ops in non-interactive mode. `clear_screen` clears the terminal and repaints the prompt. `print_key_codes` runs the linenoise debug mode: it prints each received key as a readable escape sequence until Ctrl-D; it never returns a line.
- **Key handling.** Supported keys are Enter (`\r`/`\n` -> finish line), Backspace/Delete, Left/Right, Home/End, Up/Down history navigation, Ctrl-A/E (line start/end), Ctrl-B/F (cursor left/right), Ctrl-K (kill to end), Ctrl-U (kill to start), Ctrl-W (kill previous word), Ctrl-L (clear/redraw), Tab completion, and Ctrl-D (delete at cursor if non-empty; EOF on empty line). Ctrl-C cancels the edit, discards the buffer, restores the terminal, and returns `Cancelled`. Terminal escape sequences are recognized for arrows/Home/End/Delete; unknown CSI/SS3 sequences are consumed without insertion. UTF-8 input is preserved byte-wise; cursor movement snaps to UTF-8 scalar boundaries on valid sequences and to the next byte on invalid bytes.
- **History navigation.** Up/Down move through the bound history without modifying it; the unedited draft is restored after moving past the newest entry. An accepted non-empty line is not added to history unless the caller explicitly calls `History.add`; `readline` itself does not mutate the bound history (matching the explicit `linenoiseHistoryAdd` API). This keeps callers in control of secret/masked lines.
- **Completion.** Tab invokes the completer with the prefix before the cursor. Zero candidates do nothing; one candidate replaces the prefix; several insert their longest common prefix and show the candidate list below the prompt, cycling on repeated Tab. Candidates are inserted verbatim (the caller supplies escaping); control bytes other than `\t`/`\n` are rejected by `CompletionList.add` (no-op) so a candidate cannot corrupt terminal state.
- **Hints.** After each refresh, the hinter's `Hint` is displayed after the cursor in the requested color/bold and never affects the buffer or returned line. Hints are suppressed while masked.
- **Maximum length and line ending.** The returned line excludes the Enter byte; it preserves all other bytes exactly, including invalid UTF-8 and embedded NUL bytes if supplied by the terminal binding.

### 6.3 History

```
pub fn History.new() -> History;
pub fn History.with_max_len(max_len: usize) -> History;
pub fn History.add(self: ^History, line: str) -> bool;
pub fn History.set_max_len(self: ^History, max_len: usize);
pub fn History.max_len(self: &History) -> usize;
pub fn History.len(self: &History) -> usize;
pub fn History.get(self: &History, index: usize) -> Option(str);
pub fn History.clear(self: ^History);
pub fn History.save(self: &History, path: str) -> Result(void, rw.IoErr);
pub fn History.load(self: ^History, path: str) -> Result(usize, rw.IoErr);
```

- `add(line)` ignores an empty line and lines containing `\n` or `\r` (returns `false`), appends every other line (duplicates included, matching linenoise), and when the length exceeds `max_len` drops the oldest entry (returns `true`). With `max_len == 0`, `add` always returns `false` and stores nothing.
- `set_max_len` updates the limit immediately, dropping oldest entries if the current length is larger. `get(i)` uses oldest-first indexing.
- `save` writes one line per entry followed by `\n`, creating/truncating the file with mode `0o600` (callers may pass a path in a protected directory); `load` reads at most `max_len` most-recent newline-terminated lines, strips `\r` before `\n`, skips empty lines, and returns the number of entries appended. Both propagate `IoErr` and never interpret or execute history bytes.

### 6.4 Completion helpers

```
pub fn CompletionList.new() -> CompletionList;
pub fn CompletionList.len(self: &CompletionList) -> usize;
pub fn CompletionList.is_empty(self: &CompletionList) -> bool;
pub fn CompletionList.add(self: ^CompletionList, candidate: str);
pub fn CompletionList.get(self: &CompletionList, index: usize) -> Option(str);
pub fn CompletionList.clear(self: ^CompletionList);
```

`add` copies the candidate bytes; `get` returns a borrowed view in insertion order. The completion callbacks in `Editor` use this type directly instead of the C `linenoiseCompletions`/`char **` representation.

## 7. Errors

- `ReadlineErr` implements `Error` with messages: `Io` -> the wrapped `IoErr.message()`, `Unsupported` -> `"interactive terminal is not available"`, `Cancelled` -> `"input cancelled"`, `Closed` -> `"input closed"`.
- `readline`/`Editor.readline` return `Unsupported` only for `Editor.start`; the blocking convenience on a non-TTY uses the line fallback and can still return `Io`. `feed` returns `Interrupted` for Ctrl-C/cancellation rather than an error; a binding failure is `Err(Io)`. `stop` and `hide`/`show` on an inactive editor are no-ops.
- Diagnostics: E214 at a call to interactive functions on a target whose `HAS_TERM` is false or when the terminal binding is not selected (importing the module is allowed); E300 for passing a `History` where a reference is required or mutating through a shared reference; E001 for using `Editor`/`History` through exclusive and shared borrowers concurrently.

## 8. Safety, cancellation and platform behavior

- The public API is safe; `unsafe` appears only inside the terminal binding wrappers. No pointer or raw file descriptor is exposed by the public API.
- **Terminal restoration is unconditional.** Every blocking call and `Editor.drop` restores the saved terminal attributes; non-blocking sessions restore on `Line`/`Interrupted`/`Eof` and on `stop`/`Drop`. A signal that terminates the process cannot run destructors; callers needing cleanup on signals should handle them through `std/os` and stop the editor before exiting.
- **Cancellation.** The blocking `readline` and a blocking `feed` wait are cancellation points: cancellation restores the terminal, discards the current buffer, and returns `Cancelled` (blocking) or `Interrupted` (non-blocking feed). `History.add`/`save`/`load` and `CompletionList` operations are not cancellation points.
- **Threads.** An `Editor` is not internally locked; only one thread may edit with it at a time, and `Editor` is `Send` when its callback values are `Send` so it can be moved to the thread that owns the terminal. `History` and `CompletionList` are ordinary `Send`/`Sync` owners when their contents are.
- **TTY binding.** POSIX targets use `termios`/`tcgetattr`/`tcsetattr` and non-blocking `read`/`poll` on the terminal descriptor; Windows uses console mode and `ReadConsoleInput` translated to the same key stream. The binding returns status codes shared with `std/os` (`SC_OK`, `-SC_E_IO`, `-SC_E_UNSUPPORTED`, `-SC_E_CANCELLED`), and `ReadlineErr` carries the mapped `IoErr`.
- **No tty.** Non-TTY blocking reads do not write prompts or ANSI escapes; output is only the consumed line. This supports scripts and pipes using `readline(prompt)`.

## 9. C lowering and binding contract

`std/readline` is implemented in Craft over a small terminal binding family added to `spec/bindings.md` §3:

```
int sc_term_isatty(int fd, int *out);                       // SC_OK or status
int sc_term_enter_raw(int fd, void *saved, size_t *saved_len); // save terminal state, enter raw/cbreak
int sc_term_leave_raw(int fd, const void *saved, size_t saved_len);
int sc_term_size(int fd, uint32_t *cols, uint32_t *rows);
int sc_term_read(int fd, uint8_t *buf, size_t cap, uint64_t timeout_ms, size_t *got);
int sc_term_write(int fd, const uint8_t *buf, size_t len, size_t *wrote);
int sc_term_clear(int fd);
```

- `timeout_ms == 0` means poll and return `got == 0` when nothing is ready; `UINT64_MAX` is not used (non-blocking feed always uses a bounded readiness wait), and the blocking form loops with cancellation checks. `sc_term_enter_raw` saves an opaque platform-sized state into a caller buffer owned by the editor; the binding never allocates in the editor's name beyond `saved` capacity.
- The binding is capability-gated by `HAS_TERM`, with `POSIX` and `Windows` implementations; freestanding and capability-disabled targets omit it and interactive calls are E214 at the call. `std/readline` uses `std/fs.File` only for history I/O, not for terminal raw access, so the terminal binding can operate on `std/io.Stdin`/`Stdout` without exposing descriptors in the public API.
- Generated C includes no `<readline/readline.h>` or `<linenoise.h>`; the editor state machine is Craft code. The terminal binding is the only C interaction and is listed in the unit's capability summary (`CAP_C_TERM`/OS binding family).

## 10. Port mapping from linenoise

| linenoise C API | Craft API |
|---|---|
| `linenoise(prompt)` | `readline(prompt)` / `Editor.readline` |
| `linenoiseFree(p)` | owned `String` return |
| `linenoiseEditStart/Feed/Stop` | `Editor.start` / `Editor.feed` / `Editor.stop` |
| `linenoiseHide/Show` | `Editor.hide` / `Editor.show` |
| `linenoiseSetCompletionCallback` + `linenoiseAddCompletion` | `Editor.set_completer` + `CompletionList.add` |
| `linenoiseSetHintsCallback` / free-hints callback | `Editor.set_hinter` returning owned `Option(Hint)` |
| `linenoiseHistoryAdd/SetMaxLen/Save/Load` | `History.add` / `set_max_len` / `save` / `load` |
| `linenoiseClearScreen` | `Editor.clear_screen` |
| `linenoiseSetMultiLine` | `Editor.set_multiline` |
| `linenoiseMaskModeEnable/Disable` | `Editor.set_mask(true/false)` |
| `linenoisePrintKeyCodes` | `Editor.print_key_codes` |

The global state of linenoise (one history table and one callback pair per process) is replaced by explicit `History` and `Editor` values; callers wanting the C behavior share one `History` through `Editor.with_history` or keep one long-lived `Editor`.

## 11. Tests

- **Pure state machine:** feed byte sequences without a TTY through `Editor.start`/`feed` (with a test binding or scripted terminal backend) covering insertion, movement, deletion, UTF-8 scalar boundaries, kill/yank operations, history navigation/draft restore, completion common-prefix and cycling, hints, mask mode, maximum length, Ctrl-C/D, and escaped/unknown keys.
- **Terminal integration:** PTY tests on POSIX and Windows console tests where available for raw-mode enter/leave, redraw after hide/show, clear screen, terminal size changes, and restoration after cancellation/error.
- **History:** in-memory add/limit/duplicates/clear; save/load round-trip with `\r\n` lines, empty lines, pre-existing entries, and a missing file; permission check on save.
- **Errors and capability:** `Unsupported` on a non-TTY for `start`, non-TTY `readline` fallback reading lines from a pipe, E214 when `HAS_TERM` is false or terminal binding is absent, and `Io` propagation on a closed descriptor.
- **Port parity corpus:** scripted key-input/output transcripts adapted from linenoise's test cases, checked for the same edited line, cursor position, completion list, and redraw shape; no test depends on exact escape-sequence timing.
