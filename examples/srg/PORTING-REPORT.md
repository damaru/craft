# srg — Craft port of ripgrep (`refs/examples/ripgrep`)

## Summary

`examples/srg` is a full, working reimplementation of the core ripgrep search
tool in **100% safe Craft**.  All previous `unsafe`/raw-pointer/C-FFI code from
the partial port has been replaced.  The port covers CLI option handling,
recursive traversal, ignore files, globset matching, file-type filters, the
regex engine, line and multiline searching, binary-file handling, context,
replacement, counting/list output, heading/column/vimgrep/null formatting,
and stdin.

Audit (run from `examples/srg`):

```sh
grep -nE '\bunsafe\b|\bextern\b|cinclude|\bptr\b|raw_ptr' *.craft
# no matches
```

All OS and file access goes through the safe standard library APIs
(`std/os`, `std/fs`, `std/io`, `std/rw`, `std/str`, `std/vec`), which are the
only modules in the dependency closure that touch the host.

## Files / dependency mapping

| Rust crate in `refs/examples/ripgrep/crates` | Craft file(s) | Notes |
|---|---|---|
| `grep-regex` / `regex` | `regex.craft`, `util.craft` | Bytecode NFA + explicit-stack backtracking VM; literals, classes, `\d\w\s`, anchors `^ $ \A \z`, `\b \B`, groups (capturing/named/non-capturing), alternation, `* + ? {m,n}` and lazy forms, `(?i)`, `(?P<name>...)`, `\xHH`, `\u{...}`, `\p{Any}` and ASCII approximations of common `\p{...}` properties, `-F` fixed strings, word/line constraints. |
| `grep-searcher` | `searcher.craft`, `util.craft` | File text splitting, line mode, `-U` multiline mode, `-U --multiline-dotall`, binary/NUL detection and warnings, context before/after, `--passthru`, `-v`, `-m`, `-o`, replacement `$0`/`$N`/`$name`/`${name}`, stdin data. |
| `grep-printer` | `printer.craft`, `searcher.craft` | Standard/no-heading and heading output, line numbers, columns, vimgrep, context separators, `--null`, counts (`-c`, `--count-matches`, `--include-zero`), `-l`, `--files-without-match`, quiet, binary messages. |
| `ignore` | `ignore.craft`, `glob.craft` | `.gitignore`/`.ignore`/`.rgignore`/`.git/info/exclude`, parent-directory ignore discovery up to `.git` boundaries (with `.rgignore`/`.ignore` continuing past `.git`), nested git-root epoch reset, negation, anchored/basename/dir-only rules, `--ignore-file`, `--no-ignore`, `--no-ignore-vcs`, `--no-ignore-parent`, hidden/`.git` filtering. |
| `globset` | `glob.craft` | `*`, `**`, `**/`, `?`, `[...]`/`[!...]`, escapes, brace expansion `{a,b}`, basename vs path matching, case-insensitive option, `-g`/`--glob`, `-G`/`--glob-not`, `--iglob`, `--glob-case-insensitive`. |
| `cli` (`core/args` parser in ripgrep) | `main.craft`, `opts.craft` | Clustered short options, long options, `--name=value`/separate value, `-e`, `-f`, `-A/-B/-C`, `-m`, `-r`, `-g`, `-t/-T`, `--type-add`, `--type-clear`, `--null`, `--heading`, `--column`, `--vimgrep`, `--files`, `--max-depth`, `--max-filesize` (byte/K/M/G with overflow checks). |
| `ignore::WalkBuilder` / `walkdir` | `main.craft` | Recursive walk via safe `fs.list_dir`, file/dir/symlink handling (`--follow`), max depth/size, glob/type/ignore/hidden filtering, explicit path and implicit cwd display conventions. |
| `grep-cli` file type definitions | `main.craft` | Built-in mapping for common languages/types plus `all`; custom `--type-add name:glob` and `--type-add name:include:a,b`; `--type-clear`. |
| `grep` main driver | `main.craft` | Exit statuses (0 match, 1 no match, 2 error), usage/version, stdin (`-`), multiple paths, filename display defaults, error reporting. |

Removed from the old partial port: all `unsafe` blocks, `extern "C"`, `cinclude`,
raw pointer arithmetic, libc `malloc/realloc/free`, and hand-written Linux
struct offsets.

## Tests and verification

Build:

```sh
cd examples/srg
sh build.sh
# built srg
```

Differential test against system `rg` (fixture tree created per run; 174 cases
covering fixed strings, regex features, groups/replacements, headings,
columns, vimgrep, context, multiline, binary files, gitignore/parent ignore,
globs, types, max-depth/max-filesize, stdin, and exit statuses):

```sh
python3 difftest.py        # or: sh difftest.sh
# pass=174 fail=0
```

Representative direct checks from `refs/examples/ripgrep/tests` behavior:

- SHERLOCK tests (single file, `-n`, `--column`, `-o`, `-ow`, `-x`, `-w`,
  `-F`, `-q`, `-v`, `-i`, `-S`, `-r`, named/positional groups, `-l`,
  `--files-without-match`, `-c`, `--count-matches`, `-A/-B/-C`, `--heading`,
  `-H`, `--null`) match `rg`.
- Multiline overlap tests, dot-no-newline error, `--multiline-dotall`, `-U -o`,
  and multiline context match `rg`.
- Binary file tests (explicit default, `-a`, `-c`, `--binary`, implicit
  `--no-mmap` after-match warning with offset 77041 from
  `refs/examples/ripgrep/tests/data/sherlock-nul.txt`) match `rg` byte-for-byte.
- `.gitignore` precedence, negation, nested `.git` boundary, parent ignore
  discovery, `.rgignore` no-stop, multiple search roots, `-g`/`-G`/`--iglob`,
  `-t/-T/--type-add/--type-clear`, and `--max-filesize` match `rg`.

## Craft compiler/driver issues found (with minimal repros)

These are compiler/driver bugs encountered while doing the safe port.  None
required unsafe workarounds; each was avoided with a safe coding pattern or
build-script flag, and the port is complete.  They are still genuine issues to
fix in `compiler/`.

### 1. Incremental `craft build` loses standard-library link capabilities

After a successful build, touching only the main unit and rebuilding in the
same build directory fails to link the OS runtime archive:

```sh
cat > /tmp/inc.craft <<'SC'
use io = include(std/io.craft);
fn main() -> i32 { io.println("one"); return 0; }
SC
craft build --target linux-x86_64 /tmp/inc.craft -o /tmp/inc
sed -i 's/one/two/' /tmp/inc.craft
craft build --target linux-x86_64 /tmp/inc.craft -o /tmp/inc
```

Result:

```
error: E406: link failed: unresolved symbol 'sc_fs_open' on target linux-x86_64
  note: build/io.o: undefined reference to `sc_fs_open'
```

Cause: link-set computation uses summaries collected only for units rebuilt in
this invocation; standard units are skipped when current, and their `@fnsum`
sections are not written into `.crafti` (unit_pipe.c only writes fnsum for
non-std/non-provided units).  **Workaround:** `build.sh` removes `build/` and
`*.crafti` before every build so all units are rebuilt and their summaries are
collected.

### 2. Nested `match` over `Result`/`Option` miscompiles payload tag

```craft
fn main() -> i32 {
    const r: Result(Option(i32), i32) = Ok(Some(5));
    match r {
        Ok(Some(x)) => { return x; }
        Ok(None) => { return 0; }
        Err(_) => { return 1; }
    }
}
```

Result:

```
error: E405: C compiler rejected generated C file '.../nested_match.c'
  error: aggregate value used where an integer was expected
```

Generated C contains `tmp_3 = ((int32_t)((r).payload.Ok));` (treats the nested
`Option` payload as an integer tag).  **Workaround:** use separate/nested
matches, or `fs.list_dir` + `Vec(DirEntry)` instead of nested
`Ok(Some(ent))` matching in `searcher/walker`.

### 3. Slice assignment to a reassigned `str` variable miscompiles to empty

```craft
fn main() -> i32 {
    var rest: str = "abcdef";
    const comma: i64 = 3;
    rest = rest[0..comma as usize];
    return rest.len as i32;
}
```

Builds, but exits `0` instead of `3`.  Generated C:

```c
tmp_4 = ((size_t)(comma));
tmp_3 = ((sc_str){0});
rest = tmp_3;
```

The slice expression is lowered to a zeroed `sc_str`.  **Workaround:** in
`main.craft` (`resolve_type`) and `glob.craft` (`expand_braces_into`) split loops use
integer offsets over the original string instead of reassigning a sliced `str`
variable to itself.

### 4. Top-level string `const` emits invalid C

```craft
const V: str = "hi";
fn main() -> i32 { return V.len as i32; }
```

Result:

```
error: E405: C compiler rejected generated C file
  error: expected expression before 'static'
```

**Workaround:** `main.craft` uses `fn version_str() -> str` instead of a
`const ... : str`.

## Scope notes / explicit limitations

These ripgrep features are intentionally **not** silently emulated; most
unsupported options produce a clear error (exit 2):

- `--json` output and `-E/--encoding` transcoding: report an explicit
  "not supported by srg yet" error.
- Compression/preprocessor options (`-z`, `--pre`, `--search-zip`) and
  PCRE2 (`-P`): rejected as unrecognized flags.
- Full Unicode regex tables: literals and UTF-8 byte sequences match; `.`
  advances a full scalar; `\w`/`\d`/`\s`, character classes and `\p{...}`
  are ASCII-oriented (with `\p{Any}` fully matching any scalar including
  newline).
- Color output is not implemented (`--color`, `--colors` accepted as no-ops;
  default is plain output).
- `--mmap`/`--no-mmap`, `-j/--threads`, `--no-unicode` are accepted as
  deterministic single-threaded no-ops.
- `-b/--byte-offset`, `--crlf`, `-M/--max-columns`, `--sort*`,
  `--field-*-separator`, `--context-separator` are not implemented yet and
  are rejected as unrecognized options rather than silently ignored.
- `--pre-glob`, `--type-list`, `--debug`, `--stats` are not implemented.

The safe port is complete for the implemented feature set and verified against
`rg` with 174/174 differential cases passing.
