# std/path: lexical file-path manipulation

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 2 (Q171, L-path-1): the module is pure string manipulation and needs no OS; only the choice of the native separator reads `std/target`. No item is binding-backed: the filesystem-touching operations (`canonicalize`, `exists`) are `std/fs`'s (`fs.md`), not this module's
Anchor: none
Depends on: `std/str` (`String`), `std/target` (`OS`), `std/hash` (`Hash`)
Replaces: POSIX `<libgen.h>` (`dirname`, `basename`), the string handling people write around `<stdio.h>` file names

## 2. Purpose and scope

`std/path` splits, joins, compares and normalizes file-system paths **textually**. It never touches the file system: it does not check that a path exists, does not resolve symlinks, does not read the working directory. `fs.canonicalize` (`std/fs`) is the operation that consults the OS; `normalize` here is lexical and can differ from it when symlinks are involved.

A path is a `str`: a sequence of bytes, not required to be UTF-8 (`spec/language.md` §4.4), like every name that crosses the OS boundary. `std/fs`, `std/io.read_file` and `std/process` take paths as `str`; this module makes them from components (`PathBuf.as_str`).

Not in scope: globbing, URL paths, `~` expansion (`os.home_dir`), relative-path computation between two paths (L-path-4), Windows device namespaces beyond the prefixes of §6.1.

## 3. Import

```
use path = include(std/path.sc);
```

In scope under `path`: the types `Path`, `PathBuf`, `Component`, `Components`; the constant `SEP`; the free functions `join`, `dirname`, `basename`, `extension`, `normalize`, `is_absolute`.

## 4. Types

```
pub struct Path(a: lifetime) { s: str(a) }
pub struct PathBuf { s: String }
pub enum Component(a: lifetime) { Prefix(str(a)), RootDir, CurDir, ParentDir, Normal(str(a)) }
pub struct Components(a: lifetime) { rest: str(a), front: bool }
pub const SEP: u8 = when (target.OS == target.Os.Windows) { 92 } else { 47 };       // '\' or '/'
```

- `Path(a)`: a borrowed view with the lifetime of the text it points into. `Copy`, not `Zeroable` (it holds a `str`, whose all-zero value is a null pointer; a zero `str` is not a valid value, `spec/language.md` §6.1), `Send`, `Sync`, not an owner, not GC-carrying. Lowers to the C struct of `str(a)` (`{ const uint8_t *ptr; size_t len; }`). Covariant in `a`.
- `PathBuf`: an owned path: it owns one `String`. An owner, `Drop` through its field, not `Copy`, `Zeroable` as `String` is, `Send`, `Sync`. Not GC-carrying. Lowers to the C struct of `String`.
- `Component(a)`: one step of a parsed path, `Copy`, `Send`, `Sync`. `Prefix` occurs only on Windows (§6.1); `RootDir` is the leading separator; `CurDir` is a leading `.`; `ParentDir` is `..`; `Normal` is a name.
- `Components(a)`: the iterator over a `Path`'s components, front to back. `Copy`, `Send`, `Sync`.
- `SEP`: the native separator byte. On POSIX only `/` separates components and `\` is an ordinary name byte. On Windows both `\` and `/` separate components, and output produced by this module uses `\`.

## 5. Requirements

Satisfactions provided (written in this unit):

```
satisfy(a: lifetime) Iterator(Components(a), Component(a)) { const next = Components.next; }
satisfy(a: lifetime) PartialEq(Path(a)) { const equals = Path.equals; }
satisfy(a: lifetime) Eq(Path(a)) { law reflexive by test(sample(256)); law symmetric by test(sample(256)); law transitive by test(sample(256)); }
satisfy(a: lifetime) Hash(Path(a)) { ... }          // hash of the component sequence, consistent with equals
satisfy PartialEq(PathBuf), Eq(PathBuf), Hash(PathBuf)   // as for Path of the same text
```

`equals` is **component-wise**: `a//b`, `a/b/` and `a/./b` are equal to `a/b`; `./a` and `a` are not equal (a leading `.` is a component); `..` is never cancelled. `Hash` hashes the component sequence so that `equals(p, q)` implies equal hashes (the law that `std/map` requires). `Path(a)` also satisfies `Format` (`std/fmt`) printing its text unchanged. No other requirement is declared.

## 6. Functions and methods

All functions are **total** (no traps, no errors) except those that allocate, which trap on out-of-memory as `box` does (`spec/language.md` §11.2). None blocks, none is a cancellation point (`spec/concurrency.md` §4). The functions on `Path` never allocate and are O(n) in the text length with O(1) extra space; a result `Path(a)`/`str(a)` is a sub-view of its input and carries its lifetime (the borrow of the input stays live while it is used, E001 otherwise), except where `str(static)` is stated.

### 6.1 Syntax of a path

- A **separator** is `/` (POSIX) or `/` or `\` (Windows).
- A **root** is a leading separator. On Windows a **prefix** may precede it: a drive `X:` (one ASCII letter and a colon), a UNC prefix `\\server\share`, or a verbatim prefix `\\?\` (and `\\?\UNC\server\share`, `\\.\device`). A verbatim path is not normalized: `normalize` returns it unchanged and `/` inside it is an ordinary byte.
- **Components**: split on one or more separators; empty components and every `.` except one leading `.` are skipped; `..` is kept; a trailing separator is ignored (`a/b/` has components `a`, `b`). `/` has the single component `RootDir`; the empty path has none.
- **Absolute**: POSIX: has a root. Windows: has a prefix **and** a root (`C:\x` is absolute; `C:x` has a prefix but no root, `\x` has a root but no prefix, and neither is absolute; `has_root` is true for `\x`). Otherwise relative.

### 6.2 Construction and inspection

```
pub fn Path.new(a: lifetime, s: str(a)) -> Path(a);
pub fn Path(a: lifetime).as_str(self: Path(a)) -> str(a);
pub fn Path(a: lifetime).is_empty(self: Path(a)) -> bool;
pub fn Path(a: lifetime).is_absolute(self: Path(a)) -> bool;
pub fn Path(a: lifetime).has_root(self: Path(a)) -> bool;
pub fn Path(a: lifetime).components(self: Path(a)) -> Components(a);
pub fn Components(a: lifetime).next(self: ^Components(a)) -> Option(Component(a));
pub fn Path(a: lifetime).to_path_buf(self: Path(a)) -> PathBuf;
pub fn is_absolute(p: str) -> bool;
```

`Path.new` is a total, zero-cost wrapper: any byte sequence is a path (a NUL byte is rejected later, by `std/fs`, not here). `components().next()` yields `Prefix` (Windows), then `RootDir`, then `CurDir`/`Normal`/`ParentDir` in order; `Normal(s)` borrows from the original text. `to_path_buf` copies (allocates). The free `is_absolute(p)` is `Path.new(p).is_absolute()`.

### 6.3 Splitting

```
pub fn Path(a: lifetime).parent(self: Path(a)) -> Option(Path(a));
pub fn Path(a: lifetime).file_name(self: Path(a)) -> Option(str(a));
pub fn Path(a: lifetime).file_stem(self: Path(a)) -> Option(str(a));
pub fn Path(a: lifetime).extension(self: Path(a)) -> Option(str(a));
pub fn Path(a: lifetime).strip_prefix(self: Path(a), base: Path(_)) -> Option(Path(a));
pub fn Path(a: lifetime).starts_with(self: Path(a), base: Path(_)) -> bool;
pub fn Path(a: lifetime).ends_with(self: Path(a), tail: Path(_)) -> bool;
pub fn dirname(a: lifetime, p: str(a)) -> str(a);
pub fn basename(a: lifetime, p: str(a)) -> str(a);
pub fn extension(a: lifetime, p: str(a)) -> Option(str(a));
```

- `parent` removes the last component: `/a/b` -> `/a`, `a/b` -> `a`, `a` -> the empty path (`Some`), `/` and the empty path and a bare Windows prefix -> `None`. A path ending in `..` returns its text without that component (it is lexical).
- `file_name` is the last component if it is `Normal`, otherwise `None` (`/`, `..`, `a/..`, empty). `file_stem` is `file_name` without its extension; `extension` is the text after the **last** `.` of the file name, `None` when there is no `.` or the only `.` is the first byte (`.bashrc` has no extension and stem `.bashrc`); `a.` has extension `""` and stem `a`; `a.tar.gz` has `gz` and stem `a.tar`.
- `strip_prefix(base)` returns the remainder after `base`'s components when `base` is a component-wise prefix of `self` (`/a/b/c` with `/a` -> `b/c`), else `None`; `starts_with` and `ends_with` are the same test on components, not on bytes (`/ab` does not start with `/a`).
- The **POSIX-semantics string functions** `dirname`/`basename` are for code that wants `<libgen.h>` behaviour, total on any `str`: `dirname("a")` is `"."`, `dirname("/a")` and `dirname("/")` are `"/"`, `dirname("a/b/")` is `"a"`, `dirname("")` is `"."`; `basename("a/b/")` is `"b"`, `basename("/")` is `"/"`, `basename("")` is `"."`. The results `"."`/`"/"` are `str(static)` (accepted as `str(a)`); every other result is a sub-view of `p`. `extension(p)` is `Path.new(p).extension()`.

### 6.4 Joining and rewriting (allocate)

```
pub fn Path(a: lifetime).join(self: Path(a), other: str) -> PathBuf;
pub fn Path(a: lifetime).with_extension(self: Path(a), ext: str) -> PathBuf;
pub fn Path(a: lifetime).with_file_name(self: Path(a), name: str) -> PathBuf;
pub fn Path(a: lifetime).normalize(self: Path(a)) -> PathBuf;
pub fn join(a: str, b: str) -> String;
pub fn normalize(p: str) -> String;
```

- `join`: if `other` is absolute (on Windows: has a prefix, or a root when `self` has a prefix keeps the prefix), the result is `other` alone; else `self`, one separator (`SEP`) unless `self` is empty or already ends in a separator, then `other`. No normalization: `join("a/", "../b")` is `a/../b`. `join("", "x")` is `x`. O(n+m); one allocation.
- `with_extension(ext)`: replaces the extension of the file name (`ext` without a leading `.`; `""` removes it); on a path with no file name (`/`, `..`) the result is `self` unchanged. `with_file_name(name)`: replaces the last `Normal` component, or appends `name` if the path has none; `name` containing a separator is **not** checked (it is appended as given, a call that splits into several components).
- `normalize` is lexical: separators collapse to one `SEP`, `.` components are removed, a `Normal` followed by `..` cancels both, a `..` directly after the root is dropped (`/..` -> `/`), leading `..` of a relative path are kept (`../../a`), a trailing separator is removed (except the root), and an empty result is `"."`. It never reads the OS: `a/link/..` becomes `a` even when `link` is a symlink to another directory (use `fs.canonicalize` for that). Idempotent: `normalize(normalize(p)) == normalize(p)`. Verbatim Windows paths are returned unchanged.
- The free `join`/`normalize` take and return text (`String`) for callers that never build a `Path`; each equals the `Path` method followed by `into_string`.

### 6.5 `PathBuf`

```
pub fn PathBuf.new() -> PathBuf;
pub fn PathBuf.from_str(s: str) -> PathBuf;
pub fn PathBuf.as_path(a: lifetime, self: ref(a, PathBuf)) -> Path(a);
pub fn PathBuf.as_str(a: lifetime, self: ref(a, PathBuf)) -> str(a);
pub fn PathBuf.push(self: ^PathBuf, p: str);
pub fn PathBuf.pop(self: ^PathBuf) -> bool;
pub fn PathBuf.set_file_name(self: ^PathBuf, name: str);
pub fn PathBuf.set_extension(self: ^PathBuf, ext: str) -> bool;
pub fn PathBuf.clear(self: ^PathBuf);
pub fn PathBuf.into_string(self: PathBuf) -> String;
```

`from_str` copies. `push` has the semantics of `join` applied in place (an absolute `p` replaces the content). `pop` truncates to `parent` and returns `true`, or returns `false` and leaves the buffer unchanged when there is no parent. `set_extension` is `with_extension` in place; `false` when there is no file name. `as_path` and `as_str` borrow the buffer: while the borrow is live, `push`, `pop`, `set_*` and `clear` are E001 (the growth rule of `spec/memory.md` §4a), so a `Path` can never dangle. Amortised O(1) per appended byte; allocates when the capacity is exceeded (traps on out-of-memory).

## 7. Errors

None: the module declares no error type and no function returns `Result`. A path that is invalid for the OS (NUL byte, bytes invalid on Windows) is accepted here and reported by the operation that uses it (`IoErr` of kind `InvalidInput`, `std/fs`). Compile-time diagnostics: E001 for a `Path`/`str` result kept across a mutation of the `PathBuf` it borrows; E010 for a function returning a `Path` without naming which input it borrows from; E300 for passing a `PathBuf` where `str` is expected.

## 8. Safety

No `unsafe` surface and no `unsafe satisfy`. Invariants: a `Path(a)` is a sub-view of text that is live for `a`; every split point falls on an ASCII separator or ASCII `.` byte, so sub-views never cut a multi-byte UTF-8 sequence in a valid-UTF-8 path (so valid UTF-8 in gives valid UTF-8 out, `std/utf8`), and invalid input yields invalid output only at bytes the input already had. Internally the slicing uses bounds-checked `str` range indexing (`spec/language.md` §4.4), which the proofs of `law`s can discharge by test.

## 9. C lowering and platform

Pure C99: `Path` and `Components` lower to C structs over `str`; no library call, no `<string.h>` dependency beyond what `str` already uses, no OS binding, no `PATH_MAX`. Works on freestanding targets provided `std/str`'s allocator exists for the owning operations; `Path` alone needs none. The native separator and prefix rules come from `std/target.OS` at compile time (`when`, `spec/language.md` §3.4), so only the code for the target is emitted. There is no run-time flavour switch (L-path-2).

## 10. Examples

```
use path = include(std/path.sc);

fn log_name(dir: str, run: u32) -> String {
    var p = path.PathBuf.from_str(dir);
    p.push("logs");
    p.push("run.txt");
    p.set_extension("log");
    return p.into_string();                       // "<dir>/logs/run.log"
}

fn rel(root: str, full: str) -> Option(String) {
    const r = path.Path.new(root).normalize();
    const f = path.Path.new(full).normalize();
    const tail = f.as_path().strip_prefix(r.as_path())?;
    return Some(String.from_str(tail.as_str()));   // copy: r and f die at the end of the function
}

fn demo() -> void {
    const ext = path.extension("archive.tar.gz");          // Some("gz")
    const dir = path.dirname("/usr/lib/");                 // "/usr"
    const n = path.normalize("a/./b//../c/");              // "a/c"
}
```

## 11. Open questions

- **L-path-1** Tier. **Resolved (Q171):** Tier 2 as recommended; filesystem-touching items (`canonicalize`, `exists`) are `std/fs`'s, and `std/path` has no binding-backed item. Original question: `std/path` has no OS dependency except the one-bit `OS` constant, so the catalogue's Tier 3 placement is arbitrary. Options: Tier 1 for `Path`/`Components` (allocation-free) and Tier 2 for `PathBuf`/`join`/`normalize`; or the whole module Tier 2. **Recommended: Tier 2**, listed beside `std/str`, so freestanding-with-allocator programs (loaders, embedded file systems) can use it, and `std/cli`/`std/log` do not need a hosted dependency for it.
- **L-path-2** **Resolved (group C):** one native flavour in v1; `path.posix`/`path.windows` later. Flavour: one native flavour per build (this file) vs `Flavor { Posix, Windows }` as a parameter or type (`WinPath`), which allows testing Windows rules on Linux and handling foreign paths (archives, URLs). Recommended: add `path.posix` and `path.windows` sub-APIs later; v1 native only.
- **L-path-3** `Path.new` accepts NUL and invalid Windows bytes. Alternative: a checked `Path.try_new -> Path or PathErr`. Recommended: keep total; the OS boundary checks. **Resolved (Q174):** kept total; path parameters stay `str` in v1 (a later `AsPath`, open question C23), and the OS boundary (`std/fs`, the binding) rejects a NUL or invalid bytes.
- **L-path-4** **Deferred (group C):** `relative_to`. `relative_to(base)` computing `../..` sequences (a lexical `diff_paths`): deferred; needs a decision about symlinks and `..`.
- **L-path-5** **Resolved (group C):** keep `dirname`/`basename` beside `parent`/`file_name`. Names `dirname`/`basename` (catalogue, POSIX semantics, always return text) coexist with `parent`/`file_name` (Option-returning); recommended to keep both, documented as such, since their results differ on `"a"`, `"/"` and `""`.
- **L-path-6** **Resolved (group C):** no case folding; left to the caller. `Path` equality is component-wise; many file systems are case-insensitive. Recommended: leave case folding to the caller; no `eq_ignore_case` in v1.
- **L-path-7** **Resolved (group C):** `target.Os` is enough; no addition. The native flavour is read from `std/target`: `target.OS == target.Os.Windows` (`target.md` §3); no addition needed.
