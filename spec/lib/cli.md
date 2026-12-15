# std/cli: command-line flag, option and subcommand parser

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 2 (the parser allocates: `Cmd`, `Matches`, `FromArg`, `Cmd.parse`; Q171, L-cli-1). `parse_or_exit` is **binding-backed** (OS family `sc_os_*`: arguments, exit, standard streams); importing the module is never E214, so a freestanding target imports it for the parser, and a use of `parse_or_exit` without the OS binding is E214 at the call
Anchor: `spec/language.md` §2.3 (entry point and `argv`) is normative for where the arguments come from; `spec/errors.md` §2 for the error model
Depends on: `std/str` (`String`), `std/vec` (`Vec`), `std/error` (`Error`), `std/num` (`parse_int`, `parse_int_radix`, `parse_f64`, `parse_f32`, Q179), `std/os` (`Args`, `exit`), `std/io` (`println`, `eprintln`), `std/time` (`Duration`, for `FromArg(Duration)`)
Replaces: POSIX `<unistd.h>`/`<getopt.h>` (`getopt`, `getopt_long`, `optarg`, `optind`)

## 2. Purpose and scope

`std/cli` turns a list of argument strings into typed, named values, generates the usage and help text, and reports errors in one fixed format. A program describes its interface once, as a `Cmd` value built at run time, and reads the result from a `Matches`. There is no global state (`getopt`'s `optarg`/`optind`/`opterr` globals are exactly what the module replaces), no hidden allocation outside the documented ones, and no format-string interface.

Not in scope: shell completion generation, man-page generation, interactive prompts, configuration files, environment-variable fallback (L-cli-3), locale or message translation, text wrapping of help (L-cli-5), derive-style generation from a struct (L-cli-2, needs `std/derive`).

## 3. Import

```
use cli = include(std/cli.sc);
```

In scope under `cli`: `Cmd`, `Arg`, `Matches`, `CliErr`, `CliErrKind`, `ArgParseErr`, the requirement `FromArg`, and the constructors `flag`, `option`, `positional`.

## 4. Types

```
pub enum ArgKind { Flag, Option, Positional }
pub struct Arg { name: str(static), help: str(static), kind: ArgKind, short: Option(char),
                 required: bool, repeated: bool, default: Option(str(static)), value_name: str(static) }
pub struct Cmd { name: str(static), about: str(static), version: Option(str(static)), help: bool,
                 sub_optional: bool, args: Vec(Arg), subs: Vec(Cmd) }
pub struct Matches(a: lifetime) { cmd: str(static), vals: Vec(Entry(a)), pos: Vec(str(a)),
                                  sub: Option(own(Matches(a))), sub_name: Option(str(static)) }
struct Entry(a: lifetime) { name: str(static), count: usize, vals: Vec(str(a)) }          // private
pub enum CliErrKind { Help, Version, UnknownArg, MissingValue, UnexpectedValue, MissingRequired,
                      InvalidValue, Duplicate, UnexpectedPositional, UnknownSubcommand, MissingSubcommand }
pub struct CliErr { pub kind: CliErrKind, pub arg: String, text: String }
pub struct ArgParseErr { pub msg: str(static) }
```

- `Arg`: a plain description of one argument, built with the constructors and chained setters of §6.1 (they take and return `Arg` by value). `Copy`, `Send`, `Sync`, not `Zeroable` (a `str(static)` field has no zero value), not an owner, all text `str(static)` so building a description allocates nothing. Fields are private; the setters validate nothing (validation is at `Cmd.add`).
- `Cmd`: an owner (two `Vec`s, recursively `Vec(Cmd)`); `Drop` through its fields; not `Copy`; `Send`, `Sync`. Not GC-carrying. Subcommands are moved in, so the tree is a plain owned value.
- `Matches(a)`: the result. Holds `str(a)` views into the **argument strings** passed to `parse` (and `str(static)` names and defaults), so the argument array must outlive it: the lifetime `a` is that of the `[]str(a)`. An owner (vectors, an owned subtree) with `Drop`; not `Copy`; `Send`/`Sync` when `str(a)` is (always). `sub` is `own` to break the size recursion.
- `CliErr`: an owner; `text` is the complete message ready to print (for `Help` and `Version` it is the help and version text; otherwise an `error: ...` line, a blank line and the usage line), `arg` the offending argument text (empty when none). `Send`, `Sync`, not `Copy`. `kind` is `pub` so callers can branch.
- `ArgParseErr`: a plain struct (a static reason such as `"not an integer"`), `Copy`.

## 5. Requirements

```
pub requirement FromArg(T: type) {
    fn from_arg(s: str) -> T or ArgParseErr;
}
```

The requirement has no laws; every satisfaction must be total (it never traps, whatever bytes `s` holds), which the unit's tests exercise. Satisfactions provided in this unit, which declares the requirement (orphan rule, `spec/rules.md` H.3):

- Integers `i8 i16 i32 i64 u8 u16 u32 u64 usize isize`: optional leading `-` (signed only) or `+`, then a decimal literal, or `0x`/`0o`/`0b` followed by digits; `_` is **not** accepted; the value must fit the type, else `Err("integer out of range")`; empty or other text `Err("not an integer")`. The digits are read by `std/num` (Q179): a decimal word is `num.parse_int(T, s)`; for a prefixed word `cli` strips the sign and the prefix and calls `num.parse_int_radix(u64, digits, 16 | 8 | 2)`, then applies the sign with `T.checked_from` (the prefix is `cli`'s, not `std/num`'s, which parses none). A `ParseErr` of kind `Overflow` or `Underflow` is `"integer out of range"`, any other `"not an integer"`.
- `f32`, `f64`: `num.parse_f64` and `num.parse_f32` (Q179): decimal or exponent forms with an optional sign, plus `inf`, `infinity` and `nan` (any case); correctly rounded and locale-free; `Err("not a number")` for any `ParseErr`.
- `bool`: `true`/`false`, `yes`/`no`, `on`/`off`, `1`/`0`, any ASCII case; else `Err("not a boolean")`.
- `char`: exactly one UTF-8 scalar value; `String`: copies the bytes (no validation); `Duration` (`std/time`): `Duration.parse` (`"250ms"`, `"1h30m"`), so `--timeout 5s` works; a bare integer is **not** accepted (units are mandatory, L-cli-4). The value is a `time.Duration`; it is passed to any library timeout (`timeout_ms: u64`, the library-wide convention, `lib/README.md`) as `d.as_ms_ceil()` (`time.md` §2).
- User types may satisfy `FromArg` in their own unit.

## 6. Functions and methods

All functions are non-blocking, not cancellation points (`spec/concurrency.md` §4), and O(total size of the specification and arguments) except where noted. Allocation: `Cmd.add`, `Cmd.subcommand` (vector growth), `Cmd.parse` (the `Matches` vectors and, on error, the message strings), `Matches.values` and `get` for `String`; everything else allocates nothing. Out-of-memory traps as `box` does.

### 6.1 Describing the interface

```
pub fn flag(name: str(static), help: str(static)) -> Arg;
pub fn option(name: str(static), help: str(static)) -> Arg;
pub fn positional(name: str(static), help: str(static)) -> Arg;
pub fn Arg.short(self: Arg, c: char) -> Arg;
pub fn Arg.required(self: Arg) -> Arg;
pub fn Arg.repeated(self: Arg) -> Arg;
pub fn Arg.default_value(self: Arg, v: str(static)) -> Arg;
pub fn Arg.value_name(self: Arg, v: str(static)) -> Arg;
pub fn Cmd.new(name: str(static), about: str(static)) -> Cmd;
pub fn Cmd.add(self: ^Cmd, a: Arg);
pub fn Cmd.subcommand(self: ^Cmd, sub: Cmd);
pub fn Cmd.version(self: ^Cmd, v: str(static));
pub fn Cmd.no_help(self: ^Cmd);
pub fn Cmd.subcommand_optional(self: ^Cmd);
pub fn Cmd.usage(self: &Cmd) -> String;
pub fn Cmd.help_text(self: &Cmd) -> String;
```

- `flag` takes no value (`--verbose`); `option` takes exactly one value (`--out FILE`); `positional` is matched by position. `name` is the long name without dashes (and the lookup key); for a positional it is the display name. `short(c)` adds a one-letter form. `required` makes absence an error (meaningless on a flag: trap at `add`). `repeated` lets an option appear several times (collecting every value), a flag appear several times (its `count`, as `-vvv`), or the last positional collect all remaining words. `default_value(v)` is the value when an option or positional is absent; with `required` it is a trap at `add` (contradictory). `value_name` is the placeholder in help (`<FILE>`; default `<VALUE>`).
- **Validation is at `add`/`subcommand`, and a violation traps** (`trap`, `spec/language.md` §14.4) with a message naming the argument: it is a programming error in the program's own fixed interface, found by the first run or test, not an input error. Violations: empty name, a name containing a byte outside `a-z 0-9 - _`, a duplicate long name or short letter (in one `Cmd`), a short letter that is not an ASCII letter or digit, a positional that is `repeated` and not the last one, a required positional after an optional one, `help`/`version` used as a name while the automatic flag is enabled, two subcommands with the same name, a `Cmd` with both subcommands and a `repeated` positional.
- `help` flags: unless `no_help` was called, every `Cmd` and subcommand answers `-h` and `--help` with `Err(CliErr { kind: Help, text: <help_text> })`; `version(v)` likewise enables `-V` and `--version` (`kind: Version`, text `"<name> <v>\n"`). `usage` is the one-line form `Usage: name [OPTIONS] <ARG>... [COMMAND]`; `help_text` is, in this order and with these headings, only the non-empty parts: the `name version` line, `about`, a blank line, `usage`, then `Commands:`, `Arguments:`, `Options:` sections. Each entry is `  names` padded with spaces to a common column (longest names plus two spaces), then the help text, then `[default: v]` and `[required]` suffixes where they apply; options list `-o, --out <FILE>`; automatic help/version entries are last in `Options:`. Output is deterministic, with `\n` line ends and no terminal-width logic.

### 6.2 Parsing

```
pub fn Cmd.parse(a: lifetime, self: &Cmd, argv: []str(a)) -> Matches(a) or CliErr;
pub fn Cmd.parse_args(self: &Cmd, args: os.Args) -> Matches(static) or CliErr;
pub fn Cmd.parse_or_exit(a: lifetime, self: &Cmd, argv: []str(a)) -> Matches(a);
```

`argv` **excludes the program name** (`parse_args` skips element 0 of `os.args()`; `Args` items are `str(static)`, so the result is `Matches(static)`). Rules, applied left to right at one command level:

1. `--` ends option processing: every later word is a positional (and a subcommand word is no longer recognised).
2. `--name` and `--name=value` name a long argument; for an option with no `=` the **next word is its value, whatever it looks like** (as in `getopt`: `--out -v` takes `-v` as the value); `--flag=value` is `UnexpectedValue`; a missing value at the end is `MissingValue`.
3. `-x` names a short argument; short flags cluster (`-abc`); in a cluster the first short option takes the **rest of the word** as its value (`-ofile`), or the next word when nothing remains (`-o file`); `-o=file` gives the value `=file` (no special `=` handling for short forms, as `getopt`).
4. A lone `-` is a positional (the stdin convention). A word `-5` or `-.5` is a positional when no short argument is a digit.
5. An unknown name is `UnknownArg`; the message suggests the nearest known long name by edit distance 2 or less (`did you mean '--output'?`).
6. A non-repeated option or flag given twice is `Duplicate`; a `repeated` one accumulates (flags count).
7. A word that is not an option is the next positional by declaration order; surplus words are `UnexpectedPositional`. If the `Cmd` has subcommands, the **first** non-option word must equal a subcommand name: the rest of the arguments are parsed by that subcommand's `Cmd` (its own flags, with its own `-h`), and the result is nested in `Matches.sub`; an unknown word is `UnknownSubcommand`; no word at all is `MissingSubcommand` unless `subcommand_optional`. Options of the parent must come **before** the subcommand word.
8. After all words: every `required` argument that is absent is `MissingRequired` (naming it); defaults fill absent options and positionals. A `Help` or `Version` request found at a level is returned immediately when seen, before required checks of that level.

- `parse` returns `Err(CliErr)` for every failure and never traps on input; on success the `Matches` borrows from `argv`.
- `parse_or_exit` is for `main`: on `Help` or `Version` it prints the text to standard output and calls `os.exit(0)`; on any other error it prints `text` to standard error and calls `os.exit(2)`; on success it returns. `os.exit` is declared `diverges` (`std/os` §6.4, Q149), so the arms that call it need no `unreachable()` after the call. It does **not** run `defer` blocks or drops of its callers (`os.exit`), so call it at the top of `main`.
- `CliErr.exit_code(self: &CliErr) -> i32` is `0` for `Help`/`Version`, else `2`; the message is the `Error` satisfaction's `message` (`e.message()`), the same text.

### 6.3 Reading results

```
pub fn Matches(a: lifetime).flag(self: &Matches(a), name: str) -> bool;
pub fn Matches(a: lifetime).count(self: &Matches(a), name: str) -> usize;
pub fn Matches(a: lifetime).value(self: &Matches(a), name: str) -> Option(str(a));
pub fn Matches(a: lifetime).values(self: &Matches(a), name: str) -> Vec(str(a));
pub fn Matches(a: lifetime).get(T: type, self: &Matches(a), name: str) -> Option(T) or CliErr where FromArg(T);
pub fn Matches(a: lifetime).positional(self: &Matches(a), i: usize) -> Option(str(a));
pub fn Matches(a: lifetime).subcommand(b: lifetime, self: ref(b, Matches(a))) -> Option((str(static), ref(b, Matches(a))));
```

- `flag` is true when the flag appeared at least once; `count` is its occurrences (or the number of values of an option, `0` when absent). A `name` that the command never declared **traps** (`trap("cli: unknown argument name")`), like an out-of-range index: it is a programming error, not an input error (L-cli-6). `flag` on an option name, or `value` on a flag, traps the same way.
- `value` is the first value of an option, or the default, or the positional's text; `None` if absent and without default. The `str(a)` borrows the original argument words (`--out=x.txt` gives the substring after `=`), no copy. `values` collects every value (repeated options, the repeated positional) into a new `Vec`, O(n).
- `get(T, name)` is `value(name)` then `FromArg.from_arg`; absent gives `Ok(None)`; a failed conversion is `Err(CliErr { kind: InvalidValue, arg: name, text: "error: invalid value 'x' for '--port': not an integer" })`, so `?` inside a function returning `Result(U, CliErr)` works. `get(String, ...)` copies.
- `positional(i)` is the `i`-th positional word (declaration order; for the repeated last one, its `i`-th word). `subcommand` returns the selected subcommand's name and its own `Matches`, `None` when none was given; the borrow `b` is that of the parent.

## 7. Errors

`CliErr` satisfies `Error` (`spec/errors.md` §3): `message(a, self: ref(a, CliErr)) -> str(a)` is `text`. `CliErrKind` is the plain enum of §4 (a `Copy` enum with `PartialEq`/`Eq` from the plain-enum rule). `ArgParseErr` satisfies `Error` with its static `msg`. `CliErr` is the usual error type of an application's argument layer and converts into an application error with `satisfy ErrFrom(AppErr, CliErr)` (`spec/errors.md` §2.2). Diagnostics: E505 when `get` is called with a `T` that has no `FromArg` satisfaction (the diagnostic names `FromArg(T)` and the call); E300 for passing a non-`static` string to `Arg`/`Cmd` constructors (a `String` or computed name: use a literal); E010 for returning a `str(a)` from `value` without tying it to the `argv` lifetime; E001 for modifying the `argv` vector while a `Matches` is live.

## 8. Safety

No `unsafe` surface and no `unsafe satisfy`. Invariants: every `str(a)` stored in a `Matches` is a sub-view of an argument word (splitting at ASCII `=` and `-` only, so a valid-UTF-8 word gives valid-UTF-8 views) and lives for `a`, enforced by the borrow checker through the lifetime parameter of `parse`; the specification is immutable after construction by the time `parse` takes `&Cmd`. The `own(Matches)` subtree is created and dropped only by this module.

## 9. C lowering and platform

Pure C99 over `str`, `Vec` and `String`; no OS call, no `getopt`, no global state, no locale dependence (ASCII case folding only). `Cmd.parse` works wherever an allocator exists. `parse_args` and `parse_or_exit` additionally need `std/os` (`HAS_ARGS`, `exit`) and `std/io` (standard streams) and are binding-backed (Q171): with no OS binding a use is E214 at the call (with a binding that lacks `HAS_ARGS`, `parse_args` is not declared, E200), and the program passes its own `argv` array to `parse`. A program whose `main(argc, argv)` takes the raw vector (`spec/language.md` §2.3) builds the `[]str` from the `slice(_, ptr u8)` itself (`unsafe`, `CStr.from_ptr`), or uses `os.args()`.

## 10. Examples

```
use cli = include(std/cli.sc);
use os = include(std/os.sc);
use io = include(std/io.sc);

fn build_cli() -> cli.Cmd {
    var app = cli.Cmd.new("greet", "Greets people");
    app.version("1.2.0");
    app.add(cli.flag("verbose", "more output").short('v').repeated());
    app.add(cli.option("times", "repeat count").short('n').default_value("1"));
    app.add(cli.option("timeout", "give up after").default_value("5s"));
    app.add(cli.positional("name", "who to greet").required().repeated());
    return app;
}

fn main() -> i32 {
    const app = build_cli();
    const m = app.parse_args(os.args()) or else (e) {
        if e.kind == cli.CliErrKind.Help || e.kind == cli.CliErrKind.Version { io.println(e.message()); return 0; }
        io.eprintln(e.message());
        return e.exit_code();
    };
    const times = m.get(u32, "times") or else (e) { io.eprintln(e.message()); return 2; };   // Option(u32)
    const n = times or 1;
    const loud = m.count("verbose");
    for w in m.values("name") { io.println(w); }
    return 0;
}
```

## 11. Open questions

- **L-cli-1** Tier and split. **Resolved (Q171):** one file, Tier 2; `parse_or_exit` is a binding-backed item (E214 at the call when the OS binding is not selected), the parser is usable everywhere.
- **L-cli-2** **Deferred (group C):** derive-style interface; needs field attributes. Derive-style interface (a struct with field attributes generating `Cmd` and a typed result) belongs to `std/derive` (`comptime fn` over `std/meta` reflection); it needs field attributes, which the grammar lacks. Deferred.
- **L-cli-3** **Deferred (group C):** no environment-variable fallback in v1. Environment-variable fallback (`.env_var("PORT")`): would read `os.env_get` (which returns `str(static)` from the environment snapshot, Q174, so values would still borrow, though not from `argv`). Deferred; programs read the environment and pass the value as the default.
- **L-cli-4** `FromArg(Duration)` requires units. Alternative: also accept a bare integer as milliseconds, matching `u64`-millisecond literals; rejected because `--timeout 5` would silently mean 5 ms. **Resolved (Q173):** units stay mandatory; the parsed `Duration` is bridged to a `timeout_ms: u64` parameter by `as_ms_ceil()` (rounds up, saturates), and `0` means poll, never "forever" (`std/time` §Timeout convention).
- **L-cli-5** **Deferred (group C):** no help wrapping; v1 is width-independent. Help wrapping at terminal width: needs terminal queries (`isatty`, `ioctl`); deferred, v1 is width-independent.
- **L-cli-6** **Resolved (group C):** an unknown name in `Matches.flag` and the like traps. Unknown name in `Matches.flag` etc.: trap (this file) vs return `false`/`None`. Trap catches typos at the first run; `None` hides them. Recommended: trap.
- **L-cli-7** **Deferred (group C):** the `ErrFrom(AppErr, CliErr)` boilerplate stays user-written; a derive may write it later. `ErrFrom(AppErr, CliErr)` boilerplate; a derive could generate it. Not a cli decision.
- **L-cli-8** **Resolved (Q149):** `parse_or_exit` returns on success, so it is not `diverges`; the error arms call `os.exit`, which is, and no dead `unreachable()` is needed.
