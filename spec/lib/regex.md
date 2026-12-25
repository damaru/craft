# std/regex: byte-oriented regular expressions

Tier: 2 (allocates via `Vec`/`String`)
Depends on: `std/vec`, `std/str`, `std/error`, `std/iter`
Replaces: ad hoc matchers

## Purpose

`std/regex` provides a small, deterministic, byte-oriented regular expression
engine (Thompson NFA bytecode plus backtracking VM) with capturing groups,
iteration, and replacement expansion. Patterns and haystacks are UTF-8 byte
slices; matching is leftmost-first.

## Import

```
use regex = include(std/regex.craft);
```

## Types

```
pub struct Options {
    pub case_insensitive: bool,
    pub dot_all: bool,
    pub multi_line: bool,
    pub unicode: bool,          // reserved, false in v1
    pub max_steps: u64,         // 0 = implementation default
    pub max_groups: usize,      // 0 = implementation default
}

pub struct Regex { /* private */ }

pub struct Span {
    pub found: bool,
    pub s: usize,              // start byte offset (`start()` returns this)
    pub end: usize,            // end byte offset (exclusive)
}

pub struct Captures { /* private */ }

pub enum RegexErr {
    Syntax(usize, str(static)),
    TooLarge,
    StepLimit,
}

pub struct MatchIter { /* private */ }
```

`Span.start()` returns `s` (the `start` identifier is a reserved word).

## Functions

```
pub fn Options.new() -> Options;

pub fn compile(pattern: str, opts: Options) -> Result(Regex, RegexErr);

pub fn Regex.pattern(a: lifetime, self: ref(a, Regex)) -> str(a);
pub fn Regex.group_count(self: &Regex) -> usize;
pub fn Regex.group_index(self: &Regex, name: str) -> Option(usize);
pub fn Regex.group_name(self: &Regex, index: usize) -> Option(str);
pub fn Regex.is_match(self: &Regex, haystack: str) -> bool;

pub fn Regex.find(self: &Regex, haystack: str) -> Option(Span);
pub fn Regex.try_find(self: &Regex, haystack: str) -> Result(Option(Span), RegexErr);
pub fn Regex.find_from(self: &Regex, haystack: str, from: usize) -> Option(Span);
pub fn Regex.find_captures(self: &Regex, haystack: str) -> Option(Captures);
pub fn Regex.find_captures_from(self: &Regex, haystack: str, from: usize) -> Option(Captures);

pub fn Regex.find_iter(self: &Regex, haystack: str) -> MatchIter;

pub fn Regex.replace(self: &Regex, haystack: str, replacement: str) -> String;
pub fn Regex.replace_all(self: &Regex, haystack: str, replacement: str) -> String;

pub fn Captures.new() -> Captures;
pub fn Captures.len(self: &Captures) -> usize;
pub fn Captures.get(self: &Captures, index: usize) -> Option(Span);
pub fn Captures.get_named(self: &Captures, re: ref(Regex), name: str) -> Option(Span);
pub fn Captures.slice(a: lifetime, self: &Captures, haystack: str(a), index: usize) -> Option(str(a));

pub fn MatchIter.next(self: ^MatchIter) -> Option(Span);
```

`MatchIter` implements `Iterator(MatchIter, Span)` and `IntoIter(MatchIter, MatchIter)`.

## Semantics

- Offsets are byte offsets.
- `.` advances one UTF-8 scalar when valid, otherwise one byte.
- Anchors: `^`/`$` match line boundaries when `multi_line`, else haystack boundaries; `\A`/`\z` always haystack boundaries.
- Case folding is ASCII-only.
- Empty matches advance by one UTF-8 scalar (or one byte when invalid).
- `find_from` with `from > haystack.len` returns `None`.
- Capture group 0 is the whole match; unmatched optional groups return `None`.
- Replacement expansion supports `$$`, `$0..$9`, `${name}`; unknown groups expand to empty.
- `RegexErr` implements `error.Error`.

## Limits

`max_steps` bounds VM work (0 = default 20000000). `max_groups` bounds capture groups (0 = default 256). Oversized programs return `RegexErr.TooLarge`.

## Safety

No `unsafe`, raw pointers, or `cinclude` in the public API. Tier 1/2 pure Craft over `std/vec`, `std/str`, `std/error`, `std/iter`.
