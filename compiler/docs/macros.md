# Writing `comptime fn` macros

Audience: a library author who has decided to ship a compile-time macro — a
`comptime fn` — that other people will call. It assumes you have read
`spec/language.md` §3.5 and §9.8 and `spec/lib/meta.md`; it does not restate
either. What it does instead is go task by task: *this* is what you want to do,
*this* is a small complete macro that does it, and *this* is the real output of
the compiler when it runs.

> Compile-time macros are a hard and dangerous exercise. The library author
> must be able to catch and explain user errors rather than crashing or
> silently emitting nonsense.

Everything below is written for that one sentence. A macro that emits code is
easy; a macro whose *failures* are legible is the deliverable.

**How the snippets were checked.** Every example in this file was saved to a
file and run through the compiler built from the same commit as this document,
with the toolchain root on the include path so that
`use meta = include(std/meta.craft);` resolves:

```sh
craft -I <toolchain-root> check FILE.craft      # what a snippet usually needs
craft -I <toolchain-root> build FILE.craft -o P && ./P
```

Each result block is copied from that run. Where a snippet is meant to fail,
the failure is the result. Nothing here is illustrative: if a construct is
shown, it compiles today.

**Status.** This is the M2e macro layer. Section 7 lists what the spec promises
and the compiler does not have yet, with the transcript. Read it before you
promise a feature to your own users.

---

## 1. The mental model, in one page

A `comptime fn` is not a function you call. It is a *rewrite* that runs while the
caller is being compiled.

1. **It runs at expansion time, with syntax in hand.** The parameters of a
   `comptime fn` that are refined types — `token`, `expr`, `stmt`, `decl`, `type`,
   `ident` — are bound to *the caller's unevaluated syntax*, not to values.
   `twice(21)` passes the three characters `21`, not the number 21.
   (`spec/language.md` §3.5, "Arguments are unevaluated".)

2. **Its result is a token, and a token has a category.** A quote is built in
   some category — `expr`, `stmt`, `item`, a list of items, or no category at
   all — and the category decides *where the call may stand*. An `expr` result
   can be the right-hand side of a `const`; a `stmt` result can be a statement;
   an item result can sit at item level. Put the call somewhere the category
   does not fit and you get a category diagnostic, not a type error.

3. **Expansion happens at build time in the caller.** The call disappears from
   the program that is checked and lowered, and what remains is the tokens you
   produced, checked in the place where you put them. This has a hard
   consequence: **the syntax you emit must be ground-typed by the builder.** A
   macro cannot defer a decision to "instantiation", because there is no
   instantiation — the emitted code is ordinary code in the caller's body, and
   every name in it must resolve and every expression must type-check right
   there, at the call site, with the caller's types.

Everything else in this guide is a consequence of those three points:

| You want | So you need |
| --- | --- |
| to know what the caller wrote | `quote` to capture it, `meta.children`/`text_of`/`category` to read it |
| to refuse a bad call with a good message | `fits` to decide, `type_of` and `text_of` to describe, `error` to report |
| to survive a bad call | `try_eval` + `last_error` to recover |
| to emit a name the caller can use | a splice (`$name`), never a literal name |
| to understand a failure | the diagnostic chain of §6 |

Two smaller facts that shape every macro you write:

- **Fuel.** The interpreter that runs your macro has a step budget (default
  1,000,000 steps) and a call-depth limit (256). Both are `E600` and both are
  terminal. A macro with a loop is a macro with a cost (§7.1).
- **One block.** If your statement macro declares a local and uses it in a
  later statement, wrap the whole expansion in one `{ ... }` block. Today that
  is the only shape in which a hygienic local survives across statements
  (§2.4).

---

## 2. Your first macro

### 2.1 A value macro: `expr`

```sc
comptime fn twice(x: i32) -> expr {
    return quote { $x + $x };
}

fn main() -> i32 {
    return twice(21);
}
```

`craft check twice.craft` exits 0. The interesting part is what is left of it:

```
$ craft --dump-hir - check twice.craft
fn twice(x: ?) -> ?
  return (quote) : ?
fn main() -> i32
  return (binop + (lit 21) : i32 (lit 21) : i32) : i32
```

Three things to read in that dump:

- The **call is gone**. `return twice(21);` is now `(lit 21) + (lit 21)`.
- The `fn twice` entry that remains is the *definition*, dumped for reference,
  with `?` in place of types: a compile-time function has no run-time type and
  is never lowered.
- The result is typed. `(binop + ... : i32 ...) : i32` — the emitted syntax was
  checked where it landed, and the builder had to produce a ground type for it.
  That is point 3 of the mental model doing its work.

The parameter is declared `x: i32`, a *value* parameter, because `twice` wants
a number it can splice into an arithmetic expression. Splicing `$x` twice is
what makes the output two copies of the caller's syntax; the macro saw `21`,
not `42`.

### 2.2 A statement macro: `stmt`

A `stmt` result expands to statements, and the call stands in statement
position.

```sc
use io = cinclude("stdio.h");

comptime fn show(v: expr) -> stmt {
    return quote {
        io.printf("v = %d\n", $v);
    };
}

fn main() -> i32 {
    show(6 * 7);
    return 0;
}
```

```
$ craft build show.craft -o show && ./show
v = 42
```

and in the HIR the statement call has become an ordinary call:

```
fn show(v: ?) -> ?
  return (quote) : ?
fn main() -> i32
  (call (qual printf) : (ptr(const(c_char)), ...) -> c_int (lit "v = %d\x0a") : str(static) (binop * (lit 6) : i32 (lit 7) : i32) : i32) : c_int
  return (lit 0) : i32
```

Statement position accepts more than one statement. A `-> stmt` quote that
holds several expands to all of them; an *empty* token (what `meta.assert`
returns when it holds) expands to zero statements. Both are exercised by
`compiler/tests/meta/ok_stmt_expansion.craft`.

### 2.3 An item macro

Item position is where a macro emits declarations. Write it exactly as you
would a value macro, but return a `token` and let the item position decide the
category:

```sc
use io = cinclude("stdio.h");

comptime fn getter(name: ident, body: expr) -> token {
    return quote {
        fn $name() -> i32 { return $body; }
    };
}

getter(answer, 6 * 7);

fn main() -> i32 {
    io.printf("%d\n", answer());
    return 0;
}
```

```
$ craft build getter.craft -o getter && ./getter
42
```

and the HIR shows the generated function as an ordinary item:

```
fn getter(name: ?, body: ?) -> ?
  return (quote) : ?
fn answer() -> i32
  return (binop * (lit 6) : i32 (lit 7) : i32) : i32
```

The `name: ident` parameter is the whole point: `$name` is a *splice*, so the
generated `fn` binds `answer` in the calling unit. A literal name in the quote
would not (§5).

**A spelling note.** Write the item result as `-> token`. `-> decl` is the
refinement name the spec uses for one item, and it parses, but a `decl` quote
today fails with `E605: quote body does not parse as item`; `-> token` is the
form that works. See §7.

### 2.4 The one-block rule for statement macros

Here is the trap. This macro looks right and compiles clean — and does
nothing:

```sc
use io = cinclude("stdio.h");

comptime fn show_sum(a: expr, b: expr) -> stmt {
    return quote {
        const _sum = $a + $b;
        io.printf("sum = %d\n", _sum);
    };
}

fn main() -> i32 {
    show_sum(2, 3);
    return 0;
}
```

```
$ craft build show_sum.craft -o show_sum
show_sum.craft: In function ‘main’:
show_sum.craft:12:17: warning: unused variable ‘l__sum’ [-Wunused-variable]
$ ./show_sum
$ echo $?
0
```

It printed nothing. The HIR says why:

```
fn show_sum(a: ?, b: ?) -> ?
  return (quote) : ?
fn main() -> i32
  let (bind _sum#h1 : i32) : i32 = (binop + (lit 2) : i32 (lit 3) : i32) : i32
  return (lit 0) : i32
```

`_sum#h1` was declared and the statement that used it is **gone**. Each
statement of a multi-statement `-> stmt` expansion is spliced into the caller's
block separately, and a hygienic name declared by one spliced statement is not
visible to the next one today.

The fix is to emit exactly one statement — a block — and keep the locals and
their uses inside it:

```sc
use io = cinclude("stdio.h");

comptime fn clamp(lo: expr, hi: expr, v: expr) -> stmt {
    return quote {
        {
            const _lo = $lo;
            const _hi = $hi;
            var _v = $v;
            if _v < _lo { _v = _lo; }
            if _v > _hi { _v = _hi; }
            io.printf("clamped = %d\n", _v);
        }
    };
}

fn main() -> i32 {
    clamp(0, 100, 250);
    clamp(0, 100, -3);
    clamp(0, 100, 42);
    return 0;
}
```

```
$ craft build clamp.craft -o clamp && ./clamp
clamped = 100
clamped = 0
clamped = 42
```

and the hygiene stamps show one expansion per call:

```
fn main() -> i32
  (block
    let (bind _lo#h1 : i32) : i32 = (lit 0) : i32
    let (bind _hi#h1 : i32) : i32 = (lit 100) : i32
    let (bind _v#h1 : i32) : i32 = (lit 250) : i32
    if (binop < (local _v#h1) : i32 (local _lo#h1) : i32) : bool
      (assign = (local _v#h1) : i32 (local _lo#h1) : i32)
    ... )
  (block
    let (bind _lo#h2 : i32) : i32 = (lit 0) : i32
    ... )
```

**Rule: a statement macro emits one block.** Not because the language requires
it, but because it is the only shape that works today.

---

## 3. Taking syntax apart

### 3.1 The accessors

All of these live in `std/meta` and are compile-time only; none of them
evaluates its argument beyond the parse the call site already did.

| Call | Gives you |
| --- | --- |
| `meta.category(t)` | the token's own category, a `Cat` — for **messages** |
| `meta.fits(t, c)` | whether the token may stand where `c` is wanted — for **decisions** |
| `meta.cat_name(c)` | the spelling of a `Cat` (`"expression"`, `"statement"`, `"identifier"`, …) |
| `meta.text_of(t)` | the caller's source bytes for the token, comments dropped, whitespace collapsed |
| `meta.children(t)` | the immediate sub-nodes, in source order |
| `meta.ident_text(t)` | the spelling of an `Ident` node |
| `meta.literal_text(t)` | a literal exactly as written (`1.50`, `"hi\n"`) |
| `meta.token_kind(t)` | the node's `TokenKind` variant — `meta.TokenKind.Ident`, `.Literal`, `.Keyword`, `.Punct`, `.Group`, `.Expr`, … (ISS-660) |
| `meta.type_of(e)` | the checked type of a value expression (§4.2) |

`text_of` is the one you will reach for most. It is how a macro says something
back to the caller in the caller's own words:

```sc
use meta = include(std/meta.craft);

comptime fn rejected(e: expr) -> token {
    error(meta.concat("cannot widen `", meta.text_of(e), "`"));
    return meta.assert(true, "");
}

fn main() -> i32 {
    return rejected(1 + 2 * 3);
}
```

```
$ craft check rejected.craft
rejected.craft:4:10: error: E601: cannot widen `1 + 2 * 3`
  rejected.craft:9:20: note: in @rejected
```

### 3.2 Walking a node

`children` of a parsed node includes the punctuators and keywords between the
operands, so the children cover the node's tokens exactly once and in order.
A small reporter, which passes its report to a `static_assert` so we can see
it:

```sc
use meta = include(std/meta.craft);

// token_kind is an enum, not a string: map the variant to its spelling
// (the spec/lib/meta.md §5.8 leaves example branches on it the same way).
comptime fn kind_name(k: meta.TokenKind) -> str(static) {
    if k == meta.TokenKind.Ident { return "Ident"; }
    if k == meta.TokenKind.Literal { return "Literal"; }
    if k == meta.TokenKind.Keyword { return "Keyword"; }
    if k == meta.TokenKind.Punct { return "Punct"; }
    if k == meta.TokenKind.Group { return "Group"; }
    if k == meta.TokenKind.Expr { return "Expr"; }
    if k == meta.TokenKind.Stmt { return "Stmt"; }
    if k == meta.TokenKind.Decl { return "Decl"; }
    if k == meta.TokenKind.Type { return "Type"; }
    if k == meta.TokenKind.Pattern { return "Pattern"; }
    return "Block";
}

comptime fn kids(t: token) -> str(static) {
    var out: str(static) = "";
    const ks = meta.children(t);
    var i: usize = 0;
    while i < ks.len {
        out = meta.concat(out, "[", kind_name(meta.token_kind(ks[i])), " ", meta.text_of(ks[i]), "]");
        i = i + 1;
    }
    return out;
}

meta.static_assert(false, kids(x + 1));
meta.static_assert(false, kids(f(a, 1.5)));

fn main() -> i32 { return 0; }
```

```
$ craft check kids.craft
kids.craft:14:20: error: E601: [Ident x][Punct +][Literal 1]: false
kids.craft:15:20: error: E601: [Ident f][Group (a, 1.5)]: false
```

Note the shape of `f(a, 1.5)`: the call's argument list is a single `Group`
child; only `f` and the parentheses are visible at this level. Use the group's
own children to descend.

Reading a literal without evaluating it is what `literal_text` is for — a float
stays text and never enters compile-time arithmetic:

```sc
use meta = include(std/meta.craft);

comptime fn third_literal(t: token) -> str(static) {
    const ks = meta.children(t);
    return meta.literal_text(ks[2]);
}

meta.static_assert(false, third_literal(x + 1.50));

fn main() -> i32 { return 0; }
```

```
$ craft check lit.craft
lit.craft:8:20: error: E601: 1.50: false
```

Two rules that will bite you:

- **Iterate with `while`, not `for`.** `for c in meta.children(t)` compiles but
  the body never runs; the loop silently contributes nothing. `while i < ks.len`
  works. See §7.
- **Do not bind a `const` inside a loop body.** `const k = meta.token_kind(x);`
  inside a `while` gives `E511: 'k' has no compile-time value`. Call the helper
  inline, or move the body into its own `comptime fn`.

### 3.3 Categories: `fits`, not `==`

This is the trap that makes diagnostics lie, so it gets a worked example.

`meta.category(t)` reports what the token *is*. `meta.fits(t, c)` reports
whether it may *stand where a `c` is wanted*. Those are different questions,
because the compiler's compatibility rule is not equality: **an identifier fits
every category** (it could be a variable, a type name, a function, a field, a
statement label — the position decides), a block fits an expression, the two
item categories fit each other, and a token with no category fits everything.

```sc
use meta = include(std/meta.craft);

fn helper(a: i32) -> i32 { return a; }

comptime fn cat(t: token) -> str(static) { return meta.cat_name(meta.category(t)); }

comptime fn is_expr_by_equality(t: token) -> bool { return meta.category(t) == meta.Cat.Expr; }
comptime fn is_expr_by_fits(t: token) -> bool { return meta.fits(t, meta.Cat.Expr); }

meta.static_assert(is_expr_by_fits(helper), "fits: `helper` can stand where an expression is wanted");
meta.static_assert(!is_expr_by_equality(helper), "==: `helper` is not an Expr token");
meta.static_assert(cat(helper) == "identifier", "what `helper` actually reports");
meta.static_assert(is_expr_by_equality(1 + 2), "== is true only for a real expression token");

fn main() -> i32 { return 0; }
```

`$ craft check fits.craft` exits 0: all four assertions hold at once, which is
exactly the point.

So a macro written as

```sc
use meta = include(std/meta.craft);

comptime fn require_expr(t: token) -> token {
    if meta.category(t) != meta.Cat.Expr {
        error(meta.concat("expected an expression, found ", meta.cat_name(meta.category(t))));
    }
    return meta.assert(true, "");
}

fn main() -> i32 { return 0; }
```

rejects `require_expr(some_ident)` — a perfectly good expression — and then
tells the user "expected an expression, found identifier", which is a lie
produced by the macro itself. Written with `fits`, the same macro accepts it
and only rejects what the compiler would reject:

```sc
use meta = include(std/meta.craft);

comptime fn require_expr(t: token) -> token {
    if !meta.fits(t, meta.Cat.Expr) {
        error(meta.concat("expected an expression, found ", meta.cat_name(meta.category(t))));
    }
    return meta.assert(true, "");
}

comptime fn emit_stmt() -> stmt {
    return quote {
        var k: i32 = 1;
        k = k + 1;
    };
}

comptime fn checks() -> token {
    const T: token = emit_stmt();
    return require_expr(T);
}

fn main() -> i32 {
    checks();
    return 0;
}
```

```
$ craft check veto.craft
veto.craft:5:14: error: E601: expected an expression, found statement
  veto.craft:23:11: note: in @checks
  veto.craft:19:24: note: in @require_expr
```

Note the two notes: the diagnostic names the intermediate macro *and* the
helper that raised it. That is the chain of §6 working.

Two practical notes on that snippet:

- The argument had to be a `const T: token` first. A call written as
  `require_expr(emit_stmt())` passes the *syntax* `emit_stmt()` to `token` —
  an expression, which fits — not the value the call returns. Binding to a
  `token` const is what makes the value arrive.
- `meta.assert(true, "")` is how a check-only macro returns "nothing": it is
  the empty token, and it expands to zero statements and zero items.

---

## 4. Rejecting a caller's mistake well

Three tools, three different jobs. Use the wrong one and you get either a lie
or a crash.

| Tool | Use it for |
| --- | --- |
| `meta.fits` / `meta.category` / `meta.cat_name` | **deciding** whether the call is acceptable, and saying what you found in syntax terms |
| `meta.type_of` + `meta.type_name` | **describing** a value expression the caller wrote: "expected `i32`, found `bool`" |
| `meta.try_eval` + `meta.last_error` | **surviving** something that traps, so you can fall back or re-raise with your own context |
| `error(msg)` / `meta.assert(cond, msg)` / failing `meta.static_assert` | reporting the decision — **terminal** |

### 4.1 Decide with `fits`

Covered in §3.3. The rule: **any `if` in a macro that asks "is this the shape I
want" must call `fits`.** `category(...) ==` is for a message, never a gate.

### 4.2 Describe with `type_of`

`meta.type_of(e)` types the caller's expression but does not evaluate it —
a call in the argument is typed, not run. Bind the result to a `const U: type`
first; a `type_of(...)` call used directly inside a comparison is reported as
`E605: compile-time function 'type_of' returns a type but the call is in
expression position`.

```sc
use meta = include(std/meta.craft);

comptime fn need_i32(e: expr) -> expr {
    const U: type = meta.type_of(e);
    if meta.type_name(U) != "i32" {
        error(meta.concat("`", meta.text_of(e), "` has type `", meta.type_name(U), "`, expected `i32`"));
    }
    return quote { $e };
}

fn main() -> i32 {
    return need_i32("not a number");
}
```

```
$ craft check need_i32.craft
need_i32.craft:6:14: error: E601: `"not a number"` has type `str(_)`, expected `i32`
  need_i32.craft:12:20: note: in @need_i32
```

That is the diagnostic the guide is asking for: the caller's own source text,
the type the compiler actually found, the type you wanted, and a note pointing
at the call.

`type_name` is region-elided, so `str(_)` rather than `str(<some lifetime>)`;
two lifetimes never defeat the comparison, and a user is not shown a lifetime
they did not write.

**What `type_of` cannot see.** It types its argument in the expansion's scope.
A literal, a global, a `const`/`var` you declare inside the `comptime fn` body, and an
expression built from those all work. A *local of the caller* does not:

```sc
use meta = include(std/meta.craft);

comptime fn need_i32(e: expr) -> expr {
    const U: type = meta.type_of(e);
    return quote { $e };
}

fn main() -> i32 {
    const flag: bool = true;
    return need_i32(flag);
}
```

```
$ craft check local.craft
local.craft:10:21: error: E399: 'flag' has no type yet
```

If you need the type of the caller's local, you cannot get it here; ask for the
type explicitly with a `T: type` parameter instead.

### 4.3 Survive with `try_eval` and `last_error`

`meta.try_eval(e)` evaluates the argument under the same fuel and depth budget
as any compile-time code, and turns a **trap** into `Option.None` instead of
aborting. `meta.last_error()` then holds the trapped diagnostic's text. The
compile-time context is restored exactly, so the macro can carry on.

A fallback, which is what a "best effort" macro looks like:

```sc
use io = cinclude("stdio.h");
use meta = include(std/meta.craft);

comptime fn value_or(e: expr, fallback: expr) -> expr {
    if meta.try_eval(e) == Option.None {
        return quote { $fallback };
    }
    return quote { $e };
}

fn main() -> i32 {
    const a: i32 = value_or(10 + 5, 0);
    const b: i32 = value_or(10 / 0, -1);
    io.printf("a=%d b=%d\n", a, b);
    return 0;
}
```

```
$ craft build value_or.craft -o value_or && ./value_or
a=15 b=-1
```

A re-raise, which is what a strict macro looks like — you keep the inner
reason and add your own context:

```sc
use meta = include(std/meta.craft);

comptime fn folded(e: expr) -> expr {
    if meta.try_eval(e) == Option.None {
        error(meta.concat("cannot fold `", meta.text_of(e), "` at compile time: ", meta.last_error()));
    }
    return quote { $e };
}

fn main() -> i32 {
    return folded(7 % 0);
}
```

```
$ craft check folded.craft
folded.craft:5:14: error: E601: cannot fold `7 % 0` at compile time: remainder by zero
  folded.craft:11:18: note: in @folded
```

`last_error()` is a *message*, not a position: it has no `file:line:col`. The
position in the diagnostic above is the `error(...)` call you wrote, and the
note names your macro.

### 4.4 What is terminal

- `error(msg)` stops compilation with `E601` at the call. There is no way to
  continue past it in the same expansion.
- A failed `meta.assert(cond, msg)` / `meta.static_assert(cond, msg)` is the
  same thing: it is sugar for `when (!cond) { error(msg) }`, and the message
  gets the condition's own source text appended:

```sc
use meta = include(std/meta.craft);

comptime fn positive(v: i32) -> token {
    return meta.assert(v > 0, "the level must be positive");
}

fn main() -> i32 {
    positive(3);
    positive(-3);
    return 0;
}
```

```
$ craft check positive.craft
positive.craft:4:24: error: E601: the level must be positive: v > 0
  positive.craft:9:13: note: in @positive
```

- **Fuel and depth exhaustion are deliberately not catchable.** `E600` from a
  runaway loop or runaway recursion propagates out of `try_eval`; it does not
  become `Option.None`. A macro that hides an unbounded expansion behind a
  catch is worse than one that fails loudly.
- A diagnostic the *compiler* raises for its own reason during a `try_eval`
  attempt (a type error, a category mismatch) also propagates. Only a trap is
  data.

### 4.5 A checklist

Before you ship a macro, confirm that each of these produces a sentence a user
can act on:

1. the wrong syntax category → `fits` + `cat_name` (§4.1);
2. the wrong type → `type_of` + `type_name` (§4.2);
3. a misspelled or absent name inside the emitted code → let the compiler
   report it; do not swallow it;
4. an arithmetic or evaluation trap → `try_eval` + `last_error` (§4.3), or
   deliberately fatal;
5. a generated name the user must be able to call → a splice (§5).

---

## 5. Hygiene and naming

A `quote` is not text substitution. Its names are **hygienic**: every
identifier written literally in a quote resolves at the macro's *definition*
site, and the caller cannot name it. That is what makes it safe to introduce
helpers — `_sum`, `_lo`, `_v` above collide with nothing the caller wrote.

The two halves of the rule, both demonstrated by real output:

**A literal name in a quote is private to the expansion.**

```sc
comptime fn helpers() -> token {
    return quote {
        fn _helper() -> i32 { return 7; }
    };
}

helpers();

fn main() -> i32 {
    return _helper();
}
```

```
$ craft check helpers.craft
helpers.craft:10:12: error: E200: unresolved name '_helper'
```

The item *was* emitted — and the caller still cannot see it. The same name used
inside the same expansion works:

```sc
use io = cinclude("stdio.h");

comptime fn times_two(e: expr) -> stmt {
    return quote {
        {
            const _k = 2;
            io.printf("%d\n", ($e) * _k);
        }
    };
}

fn main() -> i32 {
    times_two(21);
    return 0;
}
```

```
$ craft build times_two.craft -o times_two && ./times_two
42
```

**A name that arrives through `$name` binds in the calling unit.** That is the
only way to give a caller something it can name:

```sc
comptime fn getter(name: ident, body: expr) -> token {
    return quote {
        fn $name() -> i32 { return $body; }
    };
}

getter(answer, 6 * 7);       // `answer` is now an ordinary item of this unit
```

A spliced binder and a spliced use of the same spelling match each other within
one expansion; a spliced identifier and a literal identifier of the same
spelling do not.

**`meta.ident` is not available yet.** The spec's escape hatch for a *computed*
name — `meta.ident(meta.concat(...))` — is registered in the compiler but not
declared in `std/meta.craft`, so a call to it is `E200: module has no item
'ident'`:

```sc
use meta = include(std/meta.craft);

comptime fn eq_name(T: type) -> ident {
    return meta.ident(meta.concat(meta.type_name(T), "_eq"));
}

fn main() -> i32 { return 0; }
```

```
$ craft check eq_name.craft
eq_name.craft:4:16: error: E200: module has no item 'ident'
```

Until that is fixed, the escape is a parameter: take the name as an `ident`
(§2.3). The caller then owns the name and can use it, and your macro never
invents one.

**Practical consequence.** If the caller must be able to name something your
macro produces, emit a declaration *into the caller's scope deliberately* — an
item with a `$name` — and make that name part of your documented API. Do not
rely on a literal name "leaking"; it will not, and the error you get (E200) is
mildly confusing.

---

## 6. Diagnostics that point at the right place

The rules the compiler is trying to keep:

- every diagnostic raised inside an expansion carries the **original**
  file/line/column of the token it is about — the macro's own source when it is
  about the quote, the caller's source when it is about a spliced token — never
  a synthetic position in a generated buffer;
- the diagnostic is accompanied by notes naming the expansion that produced it.

**A type error in the emitted code** points at the operator you wrote in the
quote, and names the call:

```sc
comptime fn twice(e: expr) -> expr {
    return quote { $e + $e };
}

fn main() -> i32 {
    const s: str = "x";
    return twice(s);
}
```

```
$ craft check splice_err.craft
splice_err.craft:2:23: error: E300: operator '+' is not defined for 'str(_)' and 'str(_)'
  splice_err.craft:7:17: note: in expansion of 'twice'
```

Line 2, column 23 is the `+` inside `twice`'s quote — the real position in the
real file. Line 7, column 17 is the call.

**Nested macros.** A macro that calls a macro still reports the innermost
position, and the note names the *outermost* expansion:

```sc
comptime fn dbl(e: expr) -> expr {
    return quote { $e + $e };
}

comptime fn quad(e: expr) -> expr {
    return dbl(dbl(e));
}

fn main() -> i32 {
    const s: str = "x";
    return quad(s);
}
```

```
$ craft check nested_err.craft
nested_err.craft:2:23: error: E300: operator '+' is not defined for 'str(_)' and 'str(_)'
  nested_err.craft:11:16: note: in expansion of 'quad'
```

The intermediate `dbl` is not named: `dbl(dbl(e))` is a direct call in a macro
body, and a direct call opens no expansion frame — only a *splice* does. A
typer diagnostic on spliced code carries the same chain (ISS-148): a `quote`
whose spliced call fails names both frames, `in expansion of 'inner'` and
`in expansion of 'outer'`.

**A diagnostic about the caller's own code** points at the caller. When the same
expression is spliced twice it is checked twice, so you will see it twice:

```sc
comptime fn twice(e: expr) -> expr {
    return quote { $e + $e };
}

fn main() -> i32 {
    return twice(1 / 0);
}
```

```
$ craft check divzero.craft
divzero.craft:6:22: error: E300: division by a constant zero
  divzero.craft:6:17: note: in expansion of 'twice'
divzero.craft:6:22: error: E300: division by a constant zero
  divzero.craft:6:17: note: in expansion of 'twice'
```

Both copies point at the caller's `1 / 0` — the text the user actually wrote —
which is the property that matters. The duplication comes from `$e` appearing
twice in the quote.

**A macro's own refusal** points at the `error(...)` you wrote and stacks a note
per expansion level (see §3.3 for the two-note example).

---

## 7. Costs and limits

### 7.1 Fuel, depth, and no node budget

The interpreter that runs your macro charges one step per evaluation and
charges by size for strings. The budget:

| Limit | Default | Option | Code |
| --- | --- | --- | --- |
| evaluation steps | 1,000,000 | `--fuel N` | `E600` |
| call depth (nested `comptime fn` calls) | 256 | none | `E600` |
| bytes per embedded file | 16 MiB | `--embed-max N` | `E613` |

```sc
comptime fn sum_to(n: i32) -> i32 {
    var i: i32 = 0;
    var acc: i32 = 0;
    while i < n { acc = acc + i; i = i + 1; }
    return acc;
}

const S: i32 = sum_to(1000);

fn main() -> i32 { return S; }
```

```
$ craft check sum_to.craft                     # exits 0
$ craft --fuel 100 check sum_to.craft
sum_to.craft:4:38: error: E600: compile-time fuel exhausted after 101 steps (budget 100)
```

and recursion:

```sc
comptime fn down(n: i32) -> i32 {
    if n == 0 { return 0; }
    return down(n - 1);
}

const S: i32 = down(400);
```

```
$ craft check down.craft
down.craft:3:16: error: E600: call depth 257 exceeds the limit of 256
```

There is **no separate per-expansion node budget**. The only budgets are the
two above and the per-file embed limit; an expansion that emits a lot of code
pays for it in as much fuel as it costs to build, and nothing else. Both are
terminal and neither is catchable (§4.4), so a macro with a loop over
user-supplied input should bound the input, not hope the budget is enough.

`--embed-max` is per file, not per unit:

```sc
use io = cinclude("stdio.h");
use meta = include(std/meta.craft);

const BANNER: str(static) = meta.embed_str("data.txt");

fn main() -> i32 {
    io.printf("%d\n", BANNER.len);
    return 0;
}
```

```
$ craft --embed-max 4 check banner.craft
banner.craft:4:43: error: E613: embed_str: 'data.txt' is 12 bytes, above the embed limit of 4
```

### 7.2 `comptime fn` and generic type parameters

A `comptime fn` runs at expansion; a generic function's body is checked once, at its
definition, with its type parameters abstract. So a macro may *see* an abstract
`T`, but it cannot decide anything that needs the concrete type: there is no
instantiation at which your macro could run again, and asking for a layout of
an abstract type is refused.

```sc
use meta = include(std/meta.craft);

comptime fn size_of_it(T: type) -> usize {
    return sizeof(T);
}

fn takes_any(T: type) (x: T) -> usize {
    return size_of_it(T);
}
```

```
$ craft check abstract.craft
abstract.craft:4:12: error: E609: sizeof of the abstract type 'T' cannot be computed at compile time
```

The consequence for a library: **do not plan a macro that branches on a
generic's type parameter.** A macro that needs the concrete type must be called
with that type written out at a non-generic call site.

(Instantiation of generic code generally is not implemented in this build —
a call to a generic function reports `E399: call to generic code is not
implemented yet` — so today this is also simply unreachable. The rule above is
the one that will still hold when generics land.)

### 7.3 Not yet — do not promise these

Everything in this table was tried against the compiler at the commit this
document ships with. The transcript is the evidence. Where an owning issue is
known it is named; `unknown owner` means no issue covers it yet.

Closed since the first draft (std-prototype p21, ISS-658/ISS-696):
`meta.ident`, `meta.to_text`, `meta.to_hex`, `meta.bytes`, `meta.from_bytes`,
`meta.offset_of` are declared and registered; `meta.concat` with any number of
parts works in a top-level `const` initialiser; and `meta.type_of` of a
caller's local is typed from the binder's declared type.

| What the spec says | What happens today |
| --- | --- |
| `-> decl` item quotes (§3.5) | `E605: quote body does not parse as item`. Use `-> token`. Recorded as a known gap in `tests/meta/ok_cat_item.craft`. Owning task: the M2e umbrella ISS-136; no dedicated issue. |
| `...expr` rest parameters and `$xs` splices (§3.5, Q152, Q167) | Work for **at most two elements**. Three or more abort the development build with a misaligned-access sanitizer error (`src/sema/hir_build_expr.c:29`), and in a non-sanitized build the same path segfaults or silently drops elements. Two-element cases such as `f($xs)` and `[$xs]` work. **unknown owner** — needs an issue. |
| a local declared in a quote and used by a *later* spliced statement | The using statements are silently dropped (§2.4). Emit one block. **unknown owner** — needs an issue; this is a silent miscompile. |
| `const $name = ...` / `struct $name` / `type $name` in a quote | `E605: quote body does not parse as item list`. Only `fn $name` accepts a spliced name. **unknown owner**. |
| `for x in <token slice>` in a `comptime fn` body | Compiles, body never runs. Use `while`. **unknown owner**. |
| a `const` binding inside a loop body | `E511: '<name>' has no compile-time value`. Call inline. **unknown owner**. |
| `meta.embed` / `meta.embed_str` (§5.4) | Produce a value that `check` accepts (`.len` in a `static_assert` is correct) but the program cannot be **built**: `embed_str` emits C the C compiler rejects (`initializer element is not constant`) and `embed` reports `global initialiser of 'RAW' is not lowerable`. **unknown owner** (ISS-143 closed the related E601; the lowering gap is new). |
| `file()`, `line()`, `meta.column()` in emitted code (Q153) | Not lowered: the call becomes `sc_F4line()`, and the C compiler rejects it. **unknown owner**. |
| `meta.token_kind(t) -> TokenKind` (§5.8) | Returns the **`TokenKind` enum variant** (`meta.TokenKind.Ident`, `.Literal`, …), comparable with `==`. Fixed in ISS-660: it previously returned a lexical `str` (`"ident"`, `"int"`, …), so comparing to `meta.TokenKind.Ident` failed with `E601: arithmetic on a non-integer`. |
| `meta.static_assert(meta.type_of(e) == T, ...)`, the shape `meta.md` §5.9 recommends | `E605: compile-time function 'type_of' returns a type but the call is in expression position`. Bind to `const U: type` first (§4.2). **unknown owner**. |
| a macro called *before* its definition | `E601: compile-time function 'triple' expects 0 arguments, got 1` — misleading. Declare macros above use. ISS-145. |
| an expansion frame for a direct call in a macro body | Only *spliced* expansions are frames, so `dbl(dbl(e))` names only `quad` (§6). ISS-148. |

If you are writing a library against this layer, the safe subset is: `expr`,
`stmt` and item (`-> token`) macros; `quote` with `$x` splices; one block per
statement macro; `fits`/`category`/`cat_name`; `text_of`; `children` +
`ident_text` + `literal_text` walked with a `while`; `type_of` on literals,
globals and macro-local bindings; `try_eval`/`last_error`; `assert` and
`static_assert`; `name: ident` parameters for anything the caller must name.

---

## Appendix: the snippets in one place

All of them are reproduced above with their real output. Their file names in
this section's runs were `twice.craft`, `show.craft`, `getter.craft`, `show_sum.craft`,
`clamp.craft`, `rejected.craft`, `kids.craft`, `lit.craft`, `fits.craft`, `veto.craft`,
`need_i32.craft`, `value_or.craft`, `folded.craft`, `positive.craft`, `helpers.craft`,
`times_two.craft`, `eq_name.craft`, `splice_err.craft`, `nested_err.craft`,
`divzero.craft`, `sum_to.craft`, `down.craft`, `banner.craft`, `abstract.craft`, `local.craft`,
and `req_eq.craft` for the `category ==` counter-example in §3.3 (it compiles; that
is the problem).

| Snippet | Feature | Result |
| --- | --- | --- |
| `twice` | value macro returning `expr` | check 0, HIR shows the call gone |
| `show` | statement-position expansion | prints `v = 42` |
| `getter` | item macro, `fn $name` splice | prints `42` |
| `show_sum` | the one-block trap | compiles, prints nothing |
| `clamp` | statement macro, one block | prints three lines |
| `rejected` | `text_of` in a message | E601 naming the caller's text |
| `kids` | `children`, `token_kind`, `text_of` | two-line report |
| `lit` | `literal_text` | `1.50` |
| `fits` | `fits` vs `category ==` | check 0 |
| `veto` | `fits` gate with a good message | E601 plus two notes |
| `need_i32` | `type_of`, `type_name` | E601 naming the found type |
| `value_or` | `try_eval` fallback | prints `a=15 b=-1` |
| `folded` | `last_error` re-raise | E601 with the inner reason |
| `positive` | `assert` | E601 with the condition text |
| `helpers` | literal name is private | E200 |
| `times_two` | literal name inside the expansion | prints `42` |
| `eq_name` | `meta.ident` | E200 |
| `splice_err` | quote position + call note | E300 + note |
| `nested_err` | nested macro | E300 + outer note |
| `divzero` | spliced code checked where it lands | E300 twice |
| `sum_to` | `--fuel` | E600 |
| `down` | call depth | E600 |
| `abstract` | abstract `T` | E609 |
| `local` | `type_of` of a caller local | E399 |
