# Proposal: `meta.parse` and `meta.eval`

Status: **Adopted (ISS-218)**

Adopted with these deviations, verified against the tree at adoption: `Cat` already existed in `std/meta` (ten variants mirroring the compiler's `ParseCat`), so `parse` supports its five single-fragment variants (`Expr`, `Type`, `Stmt`, `Item`, `Pattern`) and refuses the other five with E605; `CV_ENUM` construction and unit-keyed intrinsic dispatch were already in place, so Choice A stands and E615 stays unused; the specification of both facilities lives in `spec/lib/meta.md` §5.11 because §5.9 of this tree is `meta.type_of` (Q199); `--ct-eval-depth` defaults to 32 and `--ct-nodes` to four times the fuel budget.
Amends: `spec/lib/meta.md` §3 (types), §5 (new §5.9), §6 (errors), §7 (safety), §10 (open questions); `spec/language.md` §3.2 (evaluation, fuel, determinism), §3.5 (tokens, result kinds, hygiene, positions), §15.2 (diagnostic codes).

`spec/grammar.md` is **not** amended: the surface syntax does not change. Both facilities are ordinary intrinsic declarations in a compiler-provided unit (`spec/language.md` §3.1, Q147), like `meta.concat`. `spec/errors.md` is **not** amended either; that document models run-time errors and `setjmp`, not the compiler diagnostic table, which lives in `spec/language.md` §15.2.

Depends on: `quote.c`, `splice.c`, `ct_materialise.c`, the expansion driver, and the hygiene stamps that are already present in the tree (see §8).

## Problem

A `comptime fn` today builds code in exactly one way: it writes a `quote { ... }` whose shape is fixed in the source, and splices *values* and *argument tokens* into it (`spec/language.md` §3.5, Q113, Q152). Strings are values only. The only bridge from a computed string to a name is `meta.ident`, and `spec/lib/meta.md` §5.7 is explicit that it accepts a valid identifier and nothing else. `meta.children`/`ident_text`/`literal_text` can *read* syntax, but §5.8 says nodes cannot be built or evaluated: "`quote` builds syntax, `eval` evaluates an `expr`".

That is enough for `derive_eq`, whose output shape is a function of the declaration. It is not enough when the *shape* of the output depends on data:

- a protocol or register table that arrives as an embedded file and must become typed `const`s and `match` arms;
- a schema whose field names and types are data, not source;
- a generated declaration whose existence is conditional on a translated C constant;
- a generator that must compute a value from code it did not literally write.

Q168 deliberately says converters run in the user's build system and `safec` only *reads* their output through `embed`; it also says "no codegen or pre-build hook". So the external-generator workaround is exactly what the language refuses to make ergonomic. This proposal adds the two primitives such a generator needs, in language:

- **`meta.parse(text, category) -> token`** — parse a computed `str` into a token tree that can be spliced as code in the given category.
- **`meta.eval(tokens) -> value`** — run compile-time code obtained from a token tree and return its value; `eval` of text is spelled `meta.eval(meta.parse(text, Cat.Expr))`.

This is the dangerous corner. It makes the parser reachable from compile-time code and lets a program construct and execute syntax it did not literally write. The proposal is explicit about what that changes and what it does not.

## Design choices

### Choice A: category as an enum (recommended)

```
pub enum Cat { Expr, Type, Stmt, Item, Pattern }
```

`pub comptime fn parse(text: str, cat: Cat) -> token;`

The alternative, `cat: str` (`"expr"`), makes a typo a run-time diagnostic (a new E6xx code) that a type system could have caught. Separate intrinsics (`parse_expr`, `parse_type`, ...) would put five names on `std/meta` where one enum variant suffices, and would make a table-driven category impossible. The enum is closed, compile-time, and mirrors the existing `TokenKind` (`spec/lib/meta.md` §3), whose members already name the same categories. A `str` would need error code E615; the enum does not (an invalid category is E300, an ordinary type mismatch). The cost is that `Cat` must have a compile-time value: the interpreter must evaluate a qualified enum variant (`meta.Cat.Expr`) to a `CV_ENUM`. `CV_ENUM` exists in the value model (`compiler/src/ct/value.h`) and is used by pattern binding (`interp_pat.c`), but `interp_expr.c` has no case that *constructs* a variant value at this commit; that is a general M2e gap (the §5.8 example that compares `meta.TokenKind.Expr` has the same dependency). If that gap is deferred, Choice B (`str`) is the fallback and E615 becomes necessary.

### Choice B: no `Seq`/`Block`/`File` category (recommended)

The task names exactly five categories. `File` is not one: whole-file parsing is `include`, and a category for files would invite a second module loader. A statement *list* or item *list* is not one either: a `decl` quote already holds a list (Q152), and a caller who needs several items can splice several one-item tokens. Keeping the set closed makes the category table small and the diagnostics precise.

### Choice C: hygiene of parsed names — private (recommended)

This is the central soundness question and gets its own section (§4). Short version: a parsed token has no splice provenance, so by the provenance rule of Q152 it behaves like a name *written* in the macro, not a name spliced from the caller. Names declared in parsed text are therefore hygienic (private to the expansion) and names referenced in parsed text resolve at the definition site. Meta's existing escape hatch, `meta.ident`, remains the only way to bind a caller-visible name. The alternative — treating parsed tokens as call-site tokens (stamp 0) — would make `parse` a general name-injection and capture primitive, one string at a time; it is cheaper to implement and should be rejected.

### Choice D: `eval` accepts a token, not a string (recommended)

A single intrinsic cannot be overloaded on `token` and `str`. `meta.eval(t: token)` plus `meta.parse` covers both inputs: text is `meta.eval(meta.parse(s, Cat.Expr))`. A thin `meta.eval_text(s: str) -> expr` helper in `std/meta.sc` (ordinary SafeC, one line) is convenient but not an intrinsic. This keeps one evaluation semantics and one place where a category is chosen.

## Proposed resolution

### 1. Types and exact signatures

Added to `spec/lib/meta.md` §3 and §5.9:

```
pub enum Cat { Expr, Type, Stmt, Item, Pattern }

pub comptime fn parse(text: str, cat: Cat) -> token;
pub comptime fn eval(t: token) -> expr;

// ordinary helper, not an intrinsic
pub comptime fn eval_text(s: str) -> expr { return meta.eval(meta.parse(s, meta.Cat.Expr)); }
```

`parse` returns `token` (the general compile-time-only syntax type), never a run-time type: a `token` value at run time is E608. `eval` returns `expr` because the language has no compile-time "any value" type. That is not a fudge: when a compile-time call's result is not a `CV_TOKEN` and the call stands in expression position, `ct_expand_call` already routes the value through `ct_materialise` (`compiler/src/ct/expand_call.c`, the `want == PC_EXPR && v` branch). `ct_materialise.c` supports `int`, `bool`, `char`, `str`, `bytes`, arrays and byte slices; it refuses `CV_STRUCT`, `CV_TUPLE` and `CV_ENUM` (comment at the end of `ct_materialise.c`). So `eval` may return a value of the materialisable subset, or a `token` (which is spliced), and a struct/tuple/enum value is refused with E605 until materialisation grows. This is a real limit of this tree and must be stated in §5.9.

Per-category table (the grammar reference is `spec/grammar.md`):

| `Cat` | parse category | Accepts (exactly one) |
|---|---|---|
| `Expr` | `PC_EXPR` | one `expr` production (§2.8) |
| `Type` | `PC_TYPE` | one `type` production (§2.5) |
| `Stmt` | `PC_STMT` | one `stmt` production (§2.6); not a block, not a statement list |
| `Item` | `PC_ITEM` | one `item` production (§2.1); not a file, not an item list |
| `Pattern` | `PC_PATTERN` | one pattern production (§2.8) |

`Item` maps to `PC_ITEM`, not `PC_ITEMS`. Splicing a single-item token into an item position succeeds because the driver's `cat_fits` already accepts `PC_ITEM` for a `PC_ITEMS` position (`expand_call.c`). Trailing tokens after the one fragment are E614, not silently ignored.

### 2. What `parse` accepts

The text is a **category-constrained fragment**, not a file and not a sequence. It is lexed and parsed by the same lexer and parser the compilation uses; anything the grammar rejects is rejected here. Empty text, whitespace-only text, two expressions, an item where an expression is asked for, and unbalanced delimiters are all E614.

`parse` parses with **splices disabled**. `ct_quote_parse_toks` unconditionally sets `po.splices = true` (`compiler/src/ct/quote.c`), because it parses quote bodies, where `$x` is legal. Parsed text is not a quote: if `$` were accepted, a string could manufacture an `NK_SPLICE` node that no source `$` wrote, bypassing the E103/E604 checks. `meta.parse` must parse with `splices = false` and `compiler_unit = false`, so `$` is E614/E103 and a bodiless declaration is not accepted as an intrinsic declaration.

**Positions.** Each call registers a synthetic virtual file in the source map:

```
<meta.parse:FILE:LINE:COL#N>
```

where `FILE:LINE:COL` is the call site of `meta.parse` and `N` is a per-call-site invocation index. The file holds exactly the text, so tokens carry real positions inside the generated text. Diagnostics on generated code name this synthetic file (with the normal call-path notes); a failure of `parse` itself is reported at the call site as E614 with the generated line and column and the parser's reason. The name is derived from source positions and a deterministic invocation count, so two builds of one source produce the same names and the same output. `N` is what keeps a parse inside a loop from reusing one file id; it is bounded by fuel (see below). `meta.file()`/`line()`/`column()` in generated code report the synthetic position, not the call site: the generated text genuinely is a different file. Diagnostics still name the call path, so the reader can find the `parse` call.

**Fuel.** `parse` costs one step per call, one per started 64 bytes of text (the `meta.concat` rule, `spec/lib/meta.md` §5.7), and one per parsed node, so a huge tree costs proportionally to its size. Running out is E600.

**Result.** A `CV_TOKEN` with `node` = the parsed AST, `cat` = the `ParseCat`, `hyg` = a fresh origin for this parse call, and `pos` = the call site. No new `CtVal` kind is needed: `value.h` already stores exactly these fields for a token.

Two shapes make the intent concrete. A macro that contributes a computed expression:

```
comptime fn plus_one() -> expr {
    const t = meta.parse("1 + 1", meta.Cat.Expr);
    return quote { $t };
}
```

A macro that contributes a parsed declaration. Its names are private to the expansion, so a
declaration the caller must name is written as a quote whose *parts* are parsed; parsed text
cannot contain a `$public`, because splices are off (§2):

```
comptime fn n_const(name: str, n: i32) -> decl {
    const public = meta.ident(name);
    const value = meta.parse(meta.to_text(n), meta.Cat.Expr);
    const body = meta.parse("return 1;", meta.Cat.Stmt);   // a parsed private helper stmt
    return quote {
        pub const $public: i32 = $value;
        fn _check() -> i32 { $body }
    };
}
```

`$` splices a parsed token exactly as it splices a quote result: the token's recorded category
is what `build_token_result` checks against the position, and the parsed names keep the origin
described in §4.

### 3. What `eval` runs, and where

`eval` runs **one expression**, at compile time, in the existing interpreter. It is not a `comptime fn` body, not a statement, not an item, and not a block. A token whose category is not `Expr` (or `0`, a bare token tree, which is parsed as `PC_EXPR` with splices disabled) is E605, naming the category and the eval call.

- **Result.** The compile-time value of the expression. A `CV_TOKEN` result is spliced through the normal `build_token_result` path; a materialisable value is materialised; anything else is refused (E605), as §1 says.
- **Free names resolve in the definition-site item scope of the `comptime fn` whose body is running.** Not the call site, not the caller's unit, not the `comptime fn`'s local frame. This follows Q152: a free name in a quote resolves at the definition site; parsed text is written by the macro, so it resolves there too. R2-2 (plan `compiler-m2-resolve-modules-ct.md`, hygiene rules) already lets a free name of an imported macro denote a private item of the macro's defining unit.
- **The `comptime fn`'s parameters and locals are not visible to `eval`.** They are *spliced values*, not names: a parameter used in generated code is written into the text (e.g. `meta.to_text(n)`) and appears as a literal, or a token parameter is spliced with `$x` into a quote before evaluation. A while-loop cannot be generated by interpolating a local by name. This restriction is deliberate: it means `eval` has no ambient local frame to capture and its meaning does not depend on where inside the macro body it is called. Open question L-meta-12 asks whether to add an explicit binding mechanism later.
- **Leader: `eval` is guarded at expansion time.** `interp_expr.c` dispatches `HX_CALL` to `ct_call_body` when the callee is a `DK_CTFN`, so a `comptime fn` called by evaluated code is *interpreted*, not re-expanded. That is what keeps a nested eval inside one interpreter context.
- **Fuel and depth.** `eval` shares the enclosing `CtCtx`: the same `steps` counter and the same frame depth (`fuel.c`). It does not get a fresh budget. A nested `eval` therefore cannot multiply work: the outer budget bounds the whole tree. The frame limit is the existing `max_depth = 256` (`interp_expr.c`). In addition, each `CtCtx` carries an eval-nesting counter with a default limit of 32 (`--ct-eval-depth`); exceeding it is E616. Note that a *new outermost expansion* calls `ct_ctx_new` and so gets a fresh budget (`expand_call.c`), which is the existing per-expansion model; `eval` does not change it.
- **Error attribution.** A trap inside evaluated code goes through `ct_trap` (`calltrace.c`), which emits the diagnostic at the generated position and appends one `in @fn` note per interpreter frame. `eval` adds one note naming the `eval` call site. A fuel exhaustion is E600 naming the function and steps, as for any compile-time code.
- **Floats.** `parse` can carry a float literal as a token (it is syntax); `eval` of an expression whose value would be a float is E603, because floats are not in the compile-time value subset (Q46). The token can still be spliced into run-time code, where it is an ordinary literal.

An `eval` in a `const` initializer, where the expression's shape comes from a translated constant:

```
const LIMIT: i32 = meta.eval(meta.parse(
    meta.concat(meta.to_text(HEADER_MAX), " * 2"), meta.Cat.Expr));
```

The result is the integer the interpreter computed; `ct_materialise` writes it as an `HX_INT` with a resolved type, so it reaches run-time code as an ordinary constant.

### 4. Hygiene: parsed names are private

Q152 defines hygiene by **splice provenance**: "An item declared by an item-level expansion binds its name in the calling unit only if the name came from a splice (`$name`); a name written literally in the quote is hygienic: private to the expansion and not nameable by the caller." The implementation encodes this as an origin id per expansion: `hyg_of` walks the node's origin chain and returns the innermost quote whose span contains the node (`compiler/src/ct/hyg.c`); `hyg_declare` marks an item `DF_HYGIENIC` and keys it `(name, hyg)` (`compiler/src/ct/hyg_stamp.c`); `scope.c`'s `visible` admits a def only when `d->hyg == 0` or `d->hyg == hyg` for a non-zero query stamp.

A parsed node has **no splice provenance**. It is generated by an intrinsic, not by a `$`. The two defensible readings are:

- **Private (recommended).** A fresh origin is created for each `meta.parse` call, with `quote` span = the whole synthetic text and `call` span = the call site (`ast_origin_new`, `syntax/ast.h`). Every parsed node is inside that root span, so `hyg_of` returns the parse origin. Names declared in parsed text are then `DF_HYGIENIC`, keyed by that origin: private to the expansion, not nameable by the caller. Free names in parsed text are resolved at the definition site by the ordinary rules. Bindings and uses written in the **same** parse match (same origin); a binder in one parse and a use in another do not, and neither matches a quote-written binder. That is the same rule that already separates quote-written names from spliced names, applied consistently.
- **Caller-visible (rejected).** Give parsed tokens stamp 0, the same stamp as source and spliced call-site tokens. This makes `parse` a general injection/capture primitive: any name in a computed string would be nameable by the caller and would capture caller locals. `meta.ident` already permits one such name at a time, deliberately and with E607 validation; extending that to arbitrary token trees inverts Q152's default.

The recommendation preserves the existing escape hatch: to create a caller-visible name, build it with `meta.ident(s)` and splice it as `$name`. Because parsed text cannot contain a `$` (§2), the public name and the parsed body cannot be in the same fragment: write the outer declaration as a quote with `$public` for the `meta.ident` name and splice a parsed `expr`/`stmt`/`type` for the part whose shape is data. A declaration whose name is itself data is therefore always a quote that splices a `meta.ident(name)`; `parse` supplies the parts, not the name. This is exactly the pattern Q168 describes for `derive_eq`, with the field walk additionally parsed.

**Implementation status (checked, not assumed).** The stamp machinery exists, but the HIR builder does not yet consult it: `hir_build_expr.c` calls `scope_lookup(sc, n->name, 0, UINT32_MAX)` — the hygiene argument is 0 — and `hir_build_pat.c` writes `d->hyg = 0`. So at master `c566896` quote hygiene is specified but not enforced on the build path. `parse` cannot be sound before that wiring lands: the proposal's rule *is* Q152's rule, and it must be scheduled with, not before, the builder's switch to `hyg_of`/`hyg_lookup_defsite`. This is a schedule dependency, not a design ambiguity.

### 5. Threat model and mitigations

**This is not "the compiler runs arbitrary user code".** Compile-time code already runs: the interpreter executes `comptime fn` bodies, `when` conditions, `const` initialisers and `eval` under a fuel budget (`spec/language.md` §3.2). What is genuinely new is narrower and should be stated plainly:

1. **Syntax from bytes.** A program can turn a `str` — including one read from an embedded data file or built from translated constants — into parsed syntax. Before, strings could only become identifiers (`meta.ident`) or byte arrays.
2. **Name creation from data at token-tree scale.** Not one validated identifier, but a whole fragment whose names and shape are data.
3. **Same-interpreter execution of that syntax.** `eval` runs it with the same rules and the same fuel; it does not add a process, a JIT, a target-side evaluator, or a new I/O surface.

**Determinism (Q145).** `parse` and `eval` read nothing but their arguments: no clock, environment, locale, network, process or file. The only file a compilation reads remains what `spec/language.md` §3.2 lists; `embed` is still the only compile-time file read and is still sandboxed and hash-recorded (`spec/lib/meta.md` §5.4). A data file that becomes code is therefore an ordinary build input with a recorded hash; changing it rebuilds the unit, and two builds of one source still produce byte-identical output. The synthetic file names are derived from positions and deterministic invocation counts, not from addresses or seeds.

**Code growth.** `parse` bills per byte and per node, and `eval` runs under fuel. The splice path does not: `splice.c` and `splice_seq.c` call no `ct_step` (verified by grep at this commit), so a single quote can duplicate a large spliced token tree for free, and parsed text can be duplicated by splicing `$t` more than once. Fuel therefore does not bound output size today. This proposal adds an **expansion output budget**: the driver counts nodes emitted by one expansion (including duplicated splice trees) and fails with E617 at a configurable limit (`--ct-nodes`, a multiple of the fuel budget). This closes a hole that predates the proposal but becomes reachable from data with `parse`.

**Recursion.** `eval` can evaluate code that calls `eval`. Because all nested evaluation runs in one `CtCtx`, the shared fuel and frame limits bound it, and the eval-nesting counter (E616) gives a direct, explainable limit. There is no code path in which a nested `eval` resets the budget. If a macro call inside evaluated code were expanded at build time it would create a fresh context, but `interp_expr.c` routes `DK_CTFN` calls to `ct_call_body`, so it does not.

**Visibility.** Generated code cannot defeat `private`/`pub`: resolution uses the same scope chain and the same visibility checks. With private parsed names and definition-site resolution, a macro can reach private items of **its own** unit (as a quote already can, R2-2), never a private item of the caller's unit, and it cannot name a caller local. The caller controls the only exception: a name it chooses to splice through `meta.ident`. `eval` of a caller-supplied `expr` argument is a sharp edge: the token is call-site syntax, but `eval` resolves in the definition-site scope, so a same-spelled name can bind the macro's item rather than the caller's. The recommended rule is to accept only parsed tokens and tokens written in the macro (open question L-meta-13), which removes the edge at the cost of not supporting `comptime fn run(e: expr)` as a general evaluator.

**Parser restrictions.** `parse` uses the same `parse_tokens` and grammar; it cannot produce a construct the grammar forbids, because the construct is produced *by* the parser. Disabling splices and `compiler_unit` removes the two ways parsed text differs from source text. Anything parsed is still checked where it lands (see §7), so semantic restrictions (E608, E400, E204) apply to the generated code exactly as to source.

**Safety context.** Parsed tokens carry the safety context of the `meta.parse` call site, the same rule `meta.ident` uses (`spec/lib/meta.md` §5.7). A parse call inside an `unsafe` block in the macro's body yields tokens that may contain unsafe operations; a parse call outside `unsafe` yields tokens that cannot, because E400 fires when the generated code is checked. `parse` cannot grant `unsafe` to its caller.

**File access.** Generated code may name `include`, `cinclude` or `embed` if those names are visible at the definition site. This grants no new power: `include`/`cinclude` already read sources and headers under the search order, and `embed` remains inside its sandbox. The build report and the interface hashes continue to record those inputs.

### 6. Errors

`spec/language.md` §15.2 already uses every code in E600–E613: E600 fuel, E601 `error`, E602 non-bool `when`, E603 float, E604 splice, E605 category, E606 cycle, E607 reflection, E608 compile-time-only at run time, E609 abstract layout, E610–E613 embed. `compiler/src/base/codes.h` confirms this, and `DIAG_CODE_COUNT` is 119 with `E_399` declared outside the table. The next free numbers in the compile-time range are **E614** onward.

| Code | Raised when |
|---|---|
| **E614** | `meta.parse`: the text is not exactly one fragment of the requested category — a lexical error, an unbalanced token tree, empty/whitespace-only text, trailing tokens, or a construct the grammar rejects. The message names the generated line and column and the reason; the diagnostic is at the call site. |
| **E615** | Reserved for an invalid category **only if** Choice A is rejected and `cat: str` is adopted (an unknown category string). With the `Cat` enum it is unreachable and stays unused. |
| **E616** | `meta.eval`: eval nesting exceeds the `--ct-eval-depth` limit (default 32); the diagnostic lists the `eval` chain. |
| **E617** | Expansion output budget exceeded (`--ct-nodes`): the nodes emitted by one expansion, including duplicated splice trees, exceed the limit. |

No new code is needed for: a category mismatch at splice time (E605), a token result of the wrong kind for a position (E310, raised by `expand_call.c`), a `token` reaching run time (E608), a failed interpretation (E601/E600/E603), or an unresolved name in generated code (E200/E204). There is no "hygiene violation" error: hygiene is a stamp, not a check, and a parsed name simply is or is not visible under §4.

### 7. Interaction with existing features

- **`derive` (`spec/lib/derive.md`).** Unaffected. `derive_eq`/`derive_ord` keep writing fixed quote shapes and using `meta.ident` for public names. Once parse exists they *could* be rewritten to build satisfaction lists from data, but there is no requirement to. The hygiene rule of §4 must not change any derive output, because derive names are either literal (private) or `meta.ident`-spliced (caller-visible) exactly as today.
- **`std/meta` `fields_of`/`variants_of`.** These return compile-time structs whose fields are read in `comptime fn` code. A generator can now loop over `variants_of(T)`, build a `match` arm per variant with `meta.concat`/`to_text`, `parse` the arm sequence, and splice it. That is the intended use.
- **`when`.** `parse` and `eval` are compile-time calls and are legal wherever a compile-time call is, including a `when` condition. The condition still runs under fuel and must be `bool` (E602). An untaken branch is still not parsed, so a `parse` inside it does not run (`spec/language.md` §3.4). A parsed `when` spliced into code is re-expanded normally when the output is built; its recursion is bounded by fuel/depth like any expansion.
- **Item-level expansion and multi-item (Q152).** A `Cat.Item` token spliced at item position goes through `ct_multi_*` via `build_items`; each resulting item is checked where it lands. A parsed item that declares a run-time type is E608 if the item holds a `token`, and normal visibility/type rules otherwise. Multiple items are obtained by several parsed tokens, not by one `Item` fragment.
- **`cinclude`-translated declarations.** Translated integer and string macro constants are compile-time constants (`spec/language.md` §3.3). A generated declaration can therefore be conditional on them (`when (C.FLAG == 1)`) and can embed their text via `meta.to_text`/`meta.concat` before `parse`. `cinclude` itself still produces typed foreign declarations, not text; no mapping changes.
- **Compile-time-only types (E608).** `token` never leaks into a run-time signature. `parse` returns `token`; a run-time local/parameter/result/field of that type, an allocation of it, or a generic instantiation with it is E608. `eval` returns `expr`, which likewise is a compile-time-only refinement: using it in a run-time signature is E608. A `const` of `token` is legal only as a compile-time value; a projection that yields a run-time value is the only way out (as for `Field.name`).
- **The two `eval`s.** There is a prelude `eval(t: token) -> token` (`compiler/prelude/core.sc`), implemented by `bi_eval` as the identity on an already-evaluated argument (`compiler/src/ct/ct_builtin.c`). `meta.eval` is a different function with a different result type. **They collide in the intrinsic lookup**: `interp_expr.c` tries `ct_intrinsic("", name)` before `ct_intrinsic("std/meta", name)`, keyed by bare name, so a `meta.eval` call would currently resolve to the prelude `eval`. The implementation must either resolve by the callee's declaring unit (the correct fix; it also protects future names) or give the new intrinsic a distinct internal name and declare `meta.eval` as an ordinary wrapper. This is a bug the proposal exposes, not a new language rule.
- **`meta.ident`.** Unchanged, and remains the one supported way to make a caller-visible name. With `parse`, it becomes more important: generated declarations use `$name` from `meta.ident` for their public name and parsed text for their body.

### 8. Implementation sketch

The pieces exist; the work is one new parse entry, one new intrinsic file, and the hygiene/lookup fixes above.

**`meta.parse`.**

1. `std/meta.sc`: add `pub enum Cat { ... }` and `pub comptime fn parse(text: str, cat: Cat) -> token;`. The front end already accepts `str` and `expr` in intrinsic signatures at this commit (verified by building and checking a file that calls `meta.concat`), and `std/meta` is compiler-provided only at its bundled path (a `-I` copy is E116, per the plan's b31 note). No signature work is needed beyond the enum.
2. New `src/ct/meta_parse.c`, `bi_parse`, registered with `ct_register_intrinsic("std/meta", "parse", bi_parse)` from `ct_install.c`. It maps `Cat` → `ParseCat` with a five-row table, reads the `CV_STR` argument, and calls a shared text entry.

**What an attacker with control of a data file can do.** Suppose a macro parses text read with `embed` and evaluates it. The attacker controls syntax and therefore can (i) call any `comptime fn` or ordinary function visible at the macro's definition site, (ii) run it under the same fuel, (iii) use `embed` again only inside the existing sandbox, and (iv) declare names that are private to the expansion. The attacker cannot reach the caller's locals, cannot name a caller's private item, cannot grant `unsafe`, cannot read a file the sandbox forbids, and cannot make the build depend on anything not already recorded as an input. That is the intended ceiling: data-driven code generation inside the macro's own environment, not a takeover of the caller's environment. If L-meta-13 is decided the other way (caller `expr` tokens are evaluated), that ceiling rises and the proposal must say so explicitly; it is not recommended.
3. Implement `ct_splice_source` in `src/ct/ct_api.c`. It is currently a stub that returns 1 (`(void)`s then `return 1`). It should: `srcmap_add(s->map, synthetic, text, len)`; lex the virtual file with `lex_file`; create `OriginId org = ast_origin_new(s->ast, whole_text_span, call->pos, parent_org, intern("meta.parse"))`; call `parse_tokens(tast, toks, ntok, pcat, org, &po)` with `po.splices = false`; discard the parser's own diagnostics exactly as `ct_quote_parse_toks` does (`quote.c`, the scratch-`Ast` comment); on failure emit E614 at the call site with the first generated position; on success return `ct_tok_new(cx, node, toks, pcat, hyg=org, call->pos)`.
4. `CtCtx` needs the enclosing expansion's origin so `parent_org` is right. It does not have one today (`ct_int.h`); add `OriginId expand_org` and set it in `ct_expand_call`/`ct_expand_when`/`ct_consts` where the `Expansion` or call node is known. A parent of 0 is acceptable for a first cut (the parsed origin is still fresh and private), but nesting should chain.
5. No new splice path is needed: `build_token_result` in `expand_call.c` already accepts a `CV_TOKEN` whose `node` is non-NULL and does not re-parse it (the `else if (!n)` branch is only for token-run values). A parsed token flows through `hir_expr`/`hir_type`/`hir_stmt`/`ct_multi_*` like a quote result.

**`meta.eval`.**

1. New `src/ct/meta_eval.c`, `bi_eval`, registered under `std/meta`. Resolve the prelude-`eval` collision first (§7).
2. Validate the `CV_TOKEN`: category `PC_EXPR` or 0; if a token run with no node, parse it with `ct_quote_parse_toks` (splices off; a `$` is E614) into an expression node.
3. Build HIR at the **definition-site scope**: `hir_expr(s, defscope, UINT32_MAX, node)`. `CtCtx` has `scope` = the expansion's call-site scope, which is the wrong one. `cx->fn` is never assigned in `ct_call_body`/`run_ctfn` today; assign it, then use `cx->fn->unit->scope` (the defining unit's item scope). This is the concrete plumbing behind §3.
4. Evaluate with the existing interpreter: `ct_eval_expr_ct(cx, he, &v)`, returning `v` to the driver, which splices a `CV_TOKEN` or calls `ct_materialise`. Fuel and frames are shared because this is the same `CtCtx`.
5. Add the eval-nesting counter to `CtCtx` and check it in `bi_eval` (E616). Add the output-node counter to `Expansion` and check it in `build_expr`/`build_stmts`/`build_items`/splice instantiation (E617).

**Milestone.** The parse half reuses `quote.c`, `splice.c`, `ct_materialise.c` and the just-merged expansion driver (`expand_call.c`), so it is a natural **M2e follow-on**, after e17 (`std/meta.sc` declarations) and after the HIR builder uses the hygiene stamps (`hyg_of`/`hyg_lookup_defsite`). The eval half additionally needs (a) the interpreter to build and evaluate HIR from a parsed node, (b) enum-variant values for the `Cat` argument, and (c) `cx->fn`/definition-scope plumbing. If those are not brought forward into M2e, eval belongs in **M4** with the rest of the interpreter's value coverage; parse without eval is useful and can land earlier, but parse's output cannot be *executed* at compile time until eval lands. The proposal recommends landing both in M2e if the hygiene wiring is in that milestone, otherwise parse in M2e and eval in M4.

### 9. Options and recommendation

**(a) Both `parse` and `eval` (recommended).** Complete in-language generator: data → syntax → value, and data → syntax → generated code. Cost: the parse intrinsic, the eval intrinsic, the `ct_splice_source` implementation, the definition-scope plumbing, the intrinsic-lookup fix, the hygiene wiring, and E614/E616/E617. This is the only option that satisfies the problem statement.


**`derive` concretely.** `derive_eq(T)` keeps its current shape: a fixed quote with `$name` from `meta.ident(meta.concat(meta.type_name(T), "_eq"))` and literal field walks. A future data-driven derive could instead build the field-walk text with `meta.concat` over `fields_of(T)`, parse it as one `Cat.Stmt` fragment, and splice it; the public name stays a `meta.ident` splice so the caller can name it. Nothing in this proposal requires that rewrite, and the hygiene rule guarantees the two forms produce the same visibility for the public name and private field temporaries.
**(b) `parse` only, with `eval` expressed by splicing parsed tokens into a macro call.** Cheaper, but it does not answer the problem: splicing a parsed expression into a *call site* executes it at run time, not at compile time, and there is no way to turn a parsed expression into a compile-time value without `eval`. The prelude `eval` does not parse, so it cannot consume text. Rejected as insufficient.

**(c) Neither.** The workaround is an external generator that writes a `.sc` file, imported with `include` or read with `embed`. Q168 explicitly states there is no codegen hook and converters run in the user's build system, so this is the status quo the proposal exists to improve. It also loses the determinism story: the generated file is an input the compiler did not record unless it is embedded. Rejected.

### 10. Compatibility

- **Additive.** No existing program changes meaning: no new syntax, no new keyword, no change to any existing intrinsic or error. `std/meta` gains one enum and two declarations; a program that never calls them is unaffected.
- **Feature gate.** None in v1, matching `embed` (which is ungated and reads files). The build report and `--json` list every `parse`/`eval` call in a unit, so a policy can find them. A `--deny-meta-syntax` build flag is a cheap opt-out; a language-level `pragma` would change `grammar.md`'s pragma-name list and is not proposed here (open question L-meta-14). If the committee wants compilation to be safe by default against data-driven code, a gate is the place to add it; this proposal takes the same position as `embed`: on by default, visible in the report, sandboxed where the power is real.
- **A compiler that does not implement them.** `std/meta` declares both as intrinsic declarations. Per L-meta-4 and Q147, an intrinsic declaration the compiler does not implement is an error when the unit is built, so an old compiler fails to build `std/meta` rather than silently ignoring calls. A target that cannot run them is irrelevant: they execute on the host that runs the compiler, never on the target (`spec/lib/meta.md` §8), so a freestanding target is unaffected.
- **Interfaces and staleness.** `parse`/`eval` add no new interface record. Their inputs are source text, arguments, and (through `embed`) files whose hashes the interface already records. A unit's output remains a pure function of its sources, imported interfaces, embed records and target configuration.

### 11. Open questions

- **L-meta-11: hygiene of parsed names.** Recommended private (§4). The alternative, caller-visible, is cheaper but is a general capture primitive. The decision interacts with the unfinished Q152 wiring: if the builder does not switch to `hyg_of`/`hyg_lookup_defsite`, neither choice is enforceable and `parse` must not ship.
- **L-meta-12: may `eval` see the `comptime fn`'s local frame?** Recommended no (§3): spliced values, not names. Revisit only if a real macro needs to evaluate an expression that names a parameter; the workaround is to bake the value into the text.
- **L-meta-13: `eval` of a caller-supplied `expr` token.** Recommended: reject it (accept only tokens written by the macro, i.e. parsed or quoted), because definition-site resolution of call-site syntax can bind a same-spelled macro item. If accepted, it needs a precise statement that free names resolve at the definition site.
- **L-meta-14: budget scope and gating.** Recommended: per outer expansion (the current `CtCtx` model), with eval sharing it; optionally a per-compilation cap. Recommended: no language gate, a policy flag and build-report entries.
- **L-meta-15: `parse` and declarations.** Recommended: `Cat.Item` parses one item (§1). This is the point of the facility for generated declarations; if the committee prefers no declaration generation, drop `Item` and keep the other four categories.
- **L-meta-16: `Cat` enum vs `str`.** Recommended enum (§1). It depends on the interpreter evaluating qualified enum variants, which it does not yet do; if that is deferred past M2e, either bring it forward or fall back to `str` and allocate E615.
- **L-meta-17: caching.** Recommended no cache across `parse` calls (each call gets a fresh origin and virtual file). If virtual-file table growth matters, a cache keyed by `(text, cat)` could share the parsed AST, but it must not share the hygiene origin if parsed names are to stay per-call private; sharing an origin would let two parses bind each other's names. Revisit with measurements.

## Acceptance

- `const T = meta.parse("1 + 2", meta.Cat.Expr);` then a `comptime fn` returning a quote containing `$T` compiles, and `--dump-hir` shows the spliced expression.
- `meta.parse("1 +", meta.Cat.Expr)` is E614 at the call site with a generated column; `meta.parse("1 + 2 3", Cat.Expr)` is E614; `meta.parse("struct S { x: i32 }", Cat.Expr)` is E614.
- `meta.parse("$x", Cat.Expr)` is E614 (splices are off), not a splice.
- A parsed token spliced into a run-time signature is E608.
- `meta.eval(meta.parse("2 * 21", Cat.Expr))` in expression position yields the integer constant `42`; `meta.eval(meta.parse("return 1;", Cat.Stmt))` is E605.
- A parsed name declared inside a macro is not visible to the caller; the same name built with `meta.ident` and spliced is visible.
- A fuel-starved `eval` is E600; an eval nested past `--ct-eval-depth` is E616; an expansion whose emitted nodes exceed `--ct-nodes` is E617.
- Every existing conformance test is unchanged, and no existing diagnostic code is renumbered.
