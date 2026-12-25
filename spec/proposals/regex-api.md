# Proposal: `std/regex` — Byte-Oriented Regular Expressions

Status: **Implemented** (std/regex). Prototype lives in `examples/srg/regex.craft`; this proposal promotes the API into a standard-library module.
Amends/relates: `spec/stdlib.md` (new module row), new `spec/lib/regex.md`, `compiler/std/regex.craft`, `compiler/prelude/reqs.craft` (`Iterator`/`IntoIter`), `spec/lib/str.md`, `spec/lib/encoding.md`.
Motivation: `examples/srg` contains a safe, allocation-bounded regex engine (Thompson NFA bytecode plus backtracking VM) used by the search example, and `examples/benchmarksgame/craft/regexredux.craft` carries a separate ad hoc matcher. Applications currently have no library regex API, so each large program either embeds its own engine or drops to C. A small specified byte-oriented engine gives deterministic, portable matching without making regex part of the language.

---

## 1. Scope

`std/regex` provides compile-time fixed patterns and runtime matching over bytes:

```craft
use regex = include(std/regex.craft);

const re = regex.compile("(?i)error[: ]+(\\d+)", regex.Options.new()) or else (e) {
    // RegexErr message
    return 1;
};
const m = re.find("Error: 404", regex.Captures.new()) or else { return 2; };
if m.found {
    io.println(m.start, m.end);
}
```

### In scope

- Literals, `.`, anchors (`^`, `$`, `\A`, `\z`), character classes (`[...]`, `[^...]`, POSIX/ASCII classes), shorthands (`\d`, `\D`, `\w`, `\W`, `\s`, `\S`, `\b`, `\B`).
- Grouping (capturing, non-capturing, named), alternation, quantifiers (`*`, `+`, `?`, `{m}`, `{m,}`, `{m,n}`), lazy quantifiers.
- Escapes (`\n`, `\t`, `\r`, `\f`, `\v`, `\0`, `\xHH`, `\u{...}`), inline `(?i)`.
- Compile options: case-insensitive, dotall, multiline anchors, cache/size limits.
- Iteration over non-overlapping matches; captures including named groups.
- Replacement expansion helper using `$name`/`$1` syntax.
- `Result(T, RegexErr)` errors with byte offsets.

### Out of scope (v1)

- Backreferences and lookaround (`(?=...)`, `(?<=...)`, `(?!...)`, `(?<!...)`).
- Full Unicode property tables / `\p{...}` (v1 treats classes byte-wise; `(?u)` is not accepted).
- Runtime-compiled patterns from untrusted input are allowed, but the engine is not a ReDoS-safe guarantee across arbitrary pattern plus input sizes beyond the configured step budget.
- Streaming regex over `Reader` (read into a slice/String first).
- Replacement callbacks/closures (v1 supports expansion strings only; callers can iterate matches and build output).

## 2. Types and API

```craft
pub struct Options {
    pub case_insensitive: bool,
    pub dot_all: bool,
    pub multi_line: bool,
    pub unicode: bool,          // false in v1; reserved
    pub max_steps: u64,         // 0 = implementation default
    pub max_groups: usize,      // 0 = implementation default
}

pub struct Regex { /* private bytecode + metadata */ }

pub struct Span {
    pub found: bool,
    pub start: usize,
    pub end: usize,
}

pub struct Captures { /* private */ }

pub enum RegexErr {
    Syntax(usize, str(static)),
    TooLarge,
    StepLimit,
}
```

### Construction and inspection

```craft
pub fn Options.new() -> Options;
pub fn compile(pattern: str, opts: Options) -> Result(Regex, RegexErr);

pub fn Regex.pattern(a: lifetime, self: ref(a, Regex)) -> str(a);
pub fn Regex.group_count(self: &Regex) -> usize;
pub fn Regex.group_index(self: &Regex, name: str) -> Option(usize);
pub fn Regex.group_name(self: &Regex, index: usize) -> Option(str);
pub fn Regex.is_match(self: &Regex, haystack: str) -> bool;
```

### Searching

```craft
pub fn Regex.find(self: &Regex, haystack: str) -> Option(Span);
pub fn Regex.find_from(self: &Regex, haystack: str, from: usize) -> Option(Span);
pub fn Regex.find_captures(self: &Regex, haystack: str) -> Option(Captures);
pub fn Regex.find_captures_from(self: &Regex, haystack: str, from: usize) -> Option(Captures>;

pub fn Regex.find_iter(self: &Regex, haystack: str) -> MatchIter;
```

- `Span` offsets are byte offsets into the haystack.
- Empty matches advance by one UTF-8 scalar (or one byte when invalid) to guarantee termination, matching the behavior of common regex libraries.
- `find_from` returns a match whose start is `>= from`; `from > haystack.len` returns `None`.
- `MatchIter` yields `Span`/`Captures` according to the chosen type and implements `Iterator`.

### Captures

```craft
pub fn Captures.new() -> Captures;
pub fn Captures.len(self: &Captures) -> usize;
pub fn Captures.get(self: &Captures, index: usize) -> Option(Span);
pub fn Captures.get_named(self: &Captures, re: ref(Regex), name: str) -> Option(Span);
pub fn Captures.span(self: &Captures, index: usize) -> str(static); // callers slice with haystack via helper
```

Capture group 0 is always the whole match. Unmatched optional groups have `found == false` / `None`.

### Replacement

```craft
pub fn Regex.replace(self: &Regex, haystack: str, replacement: str) -> String;
pub fn Regex.replace_all(self: &Regex, haystack: str, replacement: str) -> String;
```

Replacement expansion supports `$$`, `$0..$9`, `${name}`, and literal text; an unknown group expands to the empty string. No closure/callback API in v1.

### Errors

`RegexErr` implements `error.Error`:

- `Syntax(offset, detail)` — invalid pattern at byte offset.
- `TooLarge` — compiled program exceeds bytecode/capture/class limits.
- `StepLimit` — matching exceeded the configured VM step budget (prevents unbounded backtracking).

## 3. Semantics

- **Byte orientation:** patterns and haystacks are UTF-8 byte slices. Literals match their UTF-8 bytes verbatim. `.` advances one UTF-8 scalar when the next bytes form a valid scalar, otherwise one byte. Character classes and shorthand classes are ASCII by default in v1; Unicode scalars can still be matched literally. This matches `examples/srg/regex.craft`.
- **Anchors:** `^`/`$` match start/end of haystack, or start/end of a line when `multi_line` is set; `\A`/`\z` always match haystack bounds.
- **Case folding:** `case_insensitive` folds ASCII letters (and preserves UTF-8 literals byte-wise).
- **Leftmost-first:** matching uses the specified NFA/backtracking priority; `find` returns the earliest starting position and the first alternative/greedy match at that position. Lazy quantifiers prefer the shortest valid continuation.
- **Step budget:** each VM instruction consumes one step; `max_steps` (or the implementation default) bounds work. Exceeding it returns the `StepLimit` error from the `*_or_err` API; `is_match`/`find` treat step exhaustion as no match. Implementations should expose the budget explicitly rather than hanging.
- **Allocation:** `compile` allocates the program and metadata; `find`/`is_match` do not allocate. `Captures` allocation is caller-provided/stack- or `Vec`-backed; `replace*` allocates the result `String`.
- **Immutability:** a compiled `Regex` is safe to share across threads (`Send`/`Sync` when its fields are); matching takes `&Regex` and has no mutable global state.

## 4. Binding and dependency profile

- **Tier 1** (no OS binding): pure Craft over `std/vec.craft`, `std/str.craft`, `std/utf8.craft`, `std/fmt.craft` (error message only), and `std/iter.craft`.
- Public API contains no `unsafe`, raw pointers, or `cinclude`.
- `Regex` layout is opaque (private fields) so the engine can change representation without breaking callers.
- No target capability is required; deterministic across targets, with no locale dependence.

## 5. Implementation plan

1. **Library extraction:** move/adapt `examples/srg/regex.craft` into `compiler/std/regex.craft`; hide internal `Inst`, `Node`, parser state; expose the API above. Reuse the NFA compiler and VM rather than adding a second engine.
2. **Options/errors:** add `Options`, `RegexErr` + `Error`, limits, and step budget; make `compile` return `Result`; convert parser error strings to `Syntax(offset, detail)`.
3. **Captures & spans:** provide `Captures` storage and named groups; expose `Span` with byte offsets; wire `MatchIter` to `Iterator`/`IntoIter`.
4. **Replacement:** implement `$` expansion and `replace`/`replace_all`.
5. **Tests:** add `compiler/tests/stdlib/fixtures/ok_std_regex.craft` covering literals, classes, anchors, quantifiers/lazy, groups/named groups, offsets, multiline/dotall/i, UTF-8 literals/scalar advancing, bounded step errors, syntax offsets, iteration and replacement.
6. **Callers:** switch `examples/srg` and the `regexredux` benchmark to `std/regex` once the std module is stable; remove duplicated local engines.
7. **Docs:** add `spec/lib/regex.md` and a `spec/stdlib.md` entry; update `book` examples if a regex chapter/example is added.

## 6. Compatibility and alternatives

- Keeping the API closer to `examples/srg` (`find(text, ^Vec(i64))`) is possible but leaks the VM capture layout; this proposal uses `Span`/`Captures` for a stable public contract.
- A full PCRE-compatible engine with backreferences/lookaround is much larger and has worse worst-case behavior; it should be a separate optional library, not `std/regex`.
- Linking a C regex library would add a binding/capability dependency and platform-dependent semantics; the byte-oriented pure-Craft engine keeps Tier 1 and cross-target determinism.

## 7. Acceptance criteria

- `std/regex` compiles with no `unsafe` and no target capability.
- All functions above are specified in `spec/lib/regex.md` and tested at runtime under the stdlib test suite.
- `examples/srg` and `regexredux` can use `std/regex` with identical match results for their existing test inputs.
- Malformed patterns return `RegexErr.Syntax(offset, detail)` instead of trapping; large/expensive patterns are bounded by explicit errors/limits.
