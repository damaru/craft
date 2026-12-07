# PRD: SafeC compiler M2, name resolution, modules, interfaces and the compile-time interpreter

Status: draft
Workspace: existing (`compiler/` on master at 96188d7 holds `src/base/` only)
Parent: docs/plans/safec-compiler.md (milestone M2; parent Requirements 8, 9, 10)
Depends on: docs/plans/compiler-base.md (M0, done); the M1 plan `docs/plans/compiler-m1-*.md` (parser, `src/syntax/ast.h`, merged before stage M2b starts; `ast.h` itself before M2a starts)
Related: `spec/language.md` §2, §3, §6.2, §6.6, §6.8, §13.1–§13.3, §15.2, Annex A (Q2, Q45, Q58, Q65, Q67, Q74, Q86, Q98, Q102, Q110, Q111, Q113, Q116, Q118, Q128, Q145, Q147, Q152, Q153, Q157, Q158, Q167, Q168, Q175, Q181); `spec/modules-and-tooling.md` §1, §5; `spec/comptime-requirements.md`; `spec/lib/meta.md`; `spec/lib/target.md`; `spec/grammar.md` §2.1, §2.9, §2.10; `spec/rules.md` §B.1, G.5; `experiments/prototype/src/ct.c`, `vm.c`, `experiments/prototype/tests/m4/`; `experiments/prototype/docs/prototype-results.md` (M4 section, gaps 4, 5, 9, 10, 12)

## Problem

After M0 and M1 the compiler can lex and parse a file into an immutable AST, and nothing else. Everything that gives a name a meaning, or runs code before run time, is missing.

- **No resolution.** Nothing binds an identifier to a declaration. `spec/language.md` §6.2 (Q128) puts locals, parameters, items, types, module qualifiers and prelude names in one namespace per scope, forbids shadowing, and fixes how `a.b` is read from the kind of `a`. Q86/E209/Q181 reserve the prelude names, and Q175 makes aliases transparent for lookup. None of this exists.
- **No modules.** `include`, `use n = include`, `cinclude` and `use n = cinclude` have two search orders (§3.3, Q2, Q157), an include-once rule (Q45), cycle errors (E202) and a visibility rule (§6.6). Importing never pastes: a unit reads another unit's interface (§2.1, Q98), and an interface goes stale in the ways listed in `spec/modules-and-tooling.md` §5 (Q102, Q145, Q158). There is no `.sci` format, no staleness test and no unit-by-unit build order.
- **No compile-time evaluation.** Steps 3 and 4 of §2.2 run on demand (Q118). `fn @`, `when`, `quote`/`$`, `eval`, `std/meta`, `embed` and `static_assert` all need an interpreter with a fuel budget, hygiene (Q58, Q113) and diagnostics that name both the quote and the call site (AC-18.4). The prototype has one (`experiments/prototype/src/vm.c`, 1,369 lines, `ct.c`, 622 lines) over its AST, but it has no hygiene (prototype-results gap 5), stops at the first error (gap 9), does not check `fn @` bodies that never run (gap 10), detects include cycles by path text only (gap 12), supports one unit and no interfaces, and cannot express `std/meta` (no types, no `type` values), multi-item splices, list splices or rest parameters.
- **No C header translation.** `cinclude` (§3.3, §13.3, Q65, Q67, Q74) must run the configured C preprocessor, translate declarations and object-like macros, and record the macro-set hash for staleness (Q158). The prototype refuses it (`ct.c:237-258`).

M3 (types) and M4 (generics) both need HIR with resolved names and an on-demand driver, so this milestone has to define HIR and the demand mechanism first.

## Goal

At the end of M2, `safec compile FILE.sc` takes a program of several units to the end of step 3 (steps 1 to 3 of §2.2, with step 4 reduced to the on-demand resolution of signatures that expansion needs), reports every M2 diagnostic with its code, and writes `FILE.sci`. An importer reads only the interface of its imports. A stale interface is detected and rebuilt (or reported as E404 under `--no-rebuild`). The compile-time interpreter runs `fn @`, `when`, quotes, splices, `eval`, `std/meta`, `embed`, strings and `static_assert` deterministically under a fuel budget. `cinclude` translates real C headers.

Pass conditions (parent plan, M2 row):
1. The prototype `m4` tests (`experiments/prototype/tests/m4/`: the 15 `.sc` files and the `inc/` tree, checked by its `run.sh`) are ported to the grammar-conformant syntax and pass (front-end half; the `// run:` half is enforced when `safec build` exists, M6).
2. A two-unit program resolves through interfaces (`tests/modules/two_unit/`, `tests/sci/`).
3. The staleness tests in `tests/scripts/test_stale_*.sh` pass.

M2 also defines `src/sema/hir.h`, the first HIR, which M3 and M4 extend with types.

## Non-goals

- **No types.** Type checking, inference, patterns' exhaustiveness, method-call adjustment, desugaring of `or`/`?`/`for`/operators/indexing (M3, M4). M2's HIR keeps the surface forms with resolved names and carries a `const Type *ty` slot that stays NULL.
- **No generics machinery.** Generic parameters and `where` are resolved as names (so a body can be walked), but requirements, satisfactions, coherence, dispatch, `Alias.name` argument substitution and the real prelude bodies are M4. Satisfactions, laws and requirement operations are recorded as opaque declarations.
- **No C emission, linking, `sc_program_init`, target-file parser** (M6, M8). M2 owns only the configuration struct, the host default and its hash (`tcfg`).
- **No borrow, unsafe or proof checking.** M2 records the safety-context stamps (Q58) that M5 reads; it does not enforce them.
- **No run-time execution of ported tests.** The m4 tests lower to C and run in the prototype; here the `// run:` expectation is kept in the file and checked from M6.
- **No compile-time floats** (Q46, CR-2 deferred): a float in compile-time code is E603. Float constant folding (Q119) is M3/M6.
- **No std library beyond the compiler-provided units M2 needs:** `std/meta.sc`, `std/target.sc` and the prelude name skeleton. `std/setjmp.sc` is M8/M10.
- **No package manager or build hook** (Q168).

## Requirements

Each is checkable by a test named in the Execution plan. "Spec" cites the normative source.

### Resolution and namespace

1. Locals, parameters, top-level items, type names, module qualifiers (`use n = include/cinclude`) and prelude names share one namespace per scope. Redeclaring a name in a block, shadowing an enclosing name (including an item, a qualifier or an import) and declaring a local that equals a module qualifier are E201. (§6.2, Q128)
2. `a.b` and `a.b(args)` resolve `a` first by the scope rules, then by kind, with no fallback: a module qualifier gives the `pub` item `b` (E200 if absent, E204 if present but private); a type gives its variant, associated function or method `b` (E200 if none); a value gives a deferred member node left for M3. A path `io.json.parse` resolves left to right. (§6.2, Q128)
3. `Alias.name` and `Alias.Variant` resolve through a `type` alias to the head declaration it denotes, following alias chains; aliases add no members. (§6.5, §6.7, Q175)
4. A top-level item, or a hand-written foreign declaration, named like a prelude name is E209 in every unit except the compiler-provided ones. A method or associated function with a prelude name is accepted (Q181). An unqualified `cinclude` of a header that declares a prelude name (C `free`) does not bring that name into scope; `use c = cinclude(stdlib.h)` makes `c.free` resolve. (§13.1, Q86, Q181)
5. A name defined both as `fn` and as `fn @` in one scope is E210; an intrinsic declaration (bodiless `fn`/`fn @`, `struct S;`, `const N: T;`) outside a compiler-provided unit is E116; a misplaced rest parameter is E117 (both raised by the M1 parser from `ParseOpts.compiler_unit`, which M2 sets from `unit_is_provided`; M2 owns the end-to-end test); pragma placement, target, duplicates and unknown names are E205 to E208; `test` items with duplicate names, non-literal names or non-item-level placement are E211 to E213. The compiler-provided units are `prelude/*`, `std/meta`, `std/target`, `std/setjmp`. (§3.1, §3.5, Q111, Q147, Q157)
6. Every unresolved name is E200 with the name and, when the name is declared later in the unit but the use is in compile-time code, a note saying compile-time code sees items in source order. (§2.2, §3.2, `spec/lib/meta.md` §5.2)

### Modules

7. `include(P)`, `use n = include(P)`, `cinclude(P)`, `use n = cinclude(P)` accept a string literal, a bare path (identifiers with `/`, `.`, `-`) or a computed compile-time `str`. The quoted form searches the including file's directory, then the `-I` directories in order, then the system directories; the bare form skips the first step; the toolchain `std` directory is the first system directory. A file that cannot be found is E200 naming the path and every directory tried. (§3.3, Q2, Q157)
8. A canonical file (real path) is loaded once per program; a repeated import in one unit is a no-op; an import cycle is E202 naming the cycle as `a.sc -> b.sc -> a.sc`; two unqualified imports making one name visible is E203 at the first use, naming both modules. Only `pub` items cross a unit boundary; a private item used from outside is E204. (§2.1, §3.3, §6.6, Q45, `spec/modules-and-tooling.md` §1)
9. `file()` is the path relative to its search root with `/` separators, never absolute. (§3.1, Q153)

### Interfaces and staleness

10. Compiling a unit writes `FILE.sci`, a versioned text file (documented in `compiler/docs/interface-format.md`) with: the source SHA-256; the imports with the hash of the interface each was compiled against and how each file was found; the target configuration, the C compiler identity, the predefined-macro hash and the hash of all of it; every `pub` declaration with its full signature; the `fn @` closure with bodies; compile-time constant values; embed records; cinclude records; names of private top-level items (for E204). Output is deterministic: no timestamps, no absolute paths, byte-identical across runs and across relocated project trees. (§2.1, Q98, Q158, CR-8)
11. An importer reads only the interface of an import. The import's source is opened only to hash it (staleness) or to compile it. (§2.1, `spec/modules-and-tooling.md` §5)
12. An interface is stale when: its recorded source hash differs from the source found by the search order; the hash of any interface it was compiled against differs; the configuration hash differs; any recorded embed re-resolves to a different root, path or hash, or is gone; or any `include`/`cinclude` re-resolves to a different file than recorded. Staleness propagates along imports. A stale or missing interface is rebuilt, dependencies first; with `--no-rebuild` it is E404 and never used. A touch that leaves content unchanged is not stale. (§5, Q102, Q145, Q158)
13. `.sci` read and write round-trip: `write(read(write(u)))` is byte-identical to `write(u)`. An unknown version or a malformed file is an input error (exit 2), never a crash.

### Compile-time evaluation

14. `fn @` bodies are resolved when the `fn @` is declared, so an unresolved name in a `fn @` that is never called is still E200. (prototype gap 10)
15. Steps 3 and 4 run on demand (Q118): a compile-time evaluation that needs a signature or constant of another item resolves it first; a demand that leads back to the evaluation that raised it is E606 naming every item in the cycle; expansion results are spliced in source order, so unit meaning does not depend on demand order. (§2.2)
16. `when` works at item, statement and expression level: the condition is evaluated under fuel and must be `bool` (E602); the untaken branch is kept as balanced tokens, neither parsed nor resolved; the taken branch is spliced with no new scope; in expression position `else` is required. In a `fn @` body a `when` whose condition depends on interpreter locals is evaluated when the interpreter reaches it, parsing and resolving the taken branch then. (§3.4, `spec/lib/meta.md` §5.8 example)
17. The interpreter evaluates HIR with a deterministic value model: integers wrap modulo 2ⁿ at their declared width (§4.1), division by zero, `MIN / -1`, an out-of-range shift or index and an out-of-range `as` stop the call with E601 naming the trap kind; a float in compile-time code is E603; a compile-time-only type at run time is E608; there is no I/O, clock, random source or environment. (§3.2, §4.1, Q46, Q145, Q147)
18. Fuel: every step costs fuel, the library costs of `spec/lib/meta.md` §5.7 and §5.8 apply, and exhausting the budget is E600 naming the function, the steps used and the budget. The default budget is 1,000,000 steps per outermost evaluation and `--fuel=N` changes it. Call depth beyond 256 frames is also E600. A budget stops an infinite loop in under one second. (§3.2)
19. `error(msg)` is E601 at the outermost call site with one note per interpreted frame (`in @f (file:line)`), also when written in run-time code; `eval(e)` of an expression with no compile-time value is E511; `static_assert(cond, msg)` is sugar for `when (!cond) { error(msg) }`, E601 with `msg` and the source text of `cond`, E511 when `cond` is not `bool`. (§3.1, §3.5, Q147)
20. A top-level `const` evaluated at compile time is evaluated lazily on first demand and cached; a `fn @` call in a `const` initializer or in run-time code is expanded where it stands. (§3.2, §6.4)

### Quotes, splices, hygiene

21. `quote { ... }` builds a token whose category is the expected type of its context, parsing its body in that category when built; a body that does not parse, or a splice of a different category, is E605 naming the quote and the call site. `$name` names a parameter or `const` of the enclosing `fn @` (E604 otherwise). (§3.5, Q110, Q113)
22. A `decl` quote holds any number of items; an item-level call expands to all of them in order. A name written literally in the quote is hygienic (private to the expansion); a name that arrived through `$name` or `meta.ident` binds in the calling unit. (§3.5, Q152, Q168)
23. `$xs` with `xs: []token` stands for zero or more elements in every sequence position listed in §3.5; each element is parsed in the category of the position (E605 with the element index); the empty-splice rules (group dropped with its brackets or keyword, `Pair($args)` becomes `Pair`) hold; a rest parameter `name: ...C` binds the remaining arguments, each parsed in `C`. (§3.5, Q152, Q167)
24. Hygiene: an identifier written in a quote resolves at the definition site of the `fn @` (its unit's scope, including that unit's import aliases); binders written in the quote cannot capture call-site names and call-site binders cannot capture quote names; spliced identifiers bind each other by spelling within one expansion; the parameter of a block literal passed as a token cannot capture a caller's name. A free name of a quote from another unit may denote only a `pub` item of that unit (E204 naming the quote and the call site). (§3.5, Q58, Q113)
25. Every node created by an expansion carries an `OriginId` (M1) from which M2 derives its hygiene stamp: the expansion whose quote wrote the node, or none when it came through a splice from the call site or was written in source (Q58). The stamp gives M5 the safety context, and the origin gives the quote position, the call position and the outermost run-time call position (Q153). A diagnostic on spliced code names both the quote and the call site (AC-18.4).
26. `file()`, `line()` and `meta.column()` denote the position of the outermost call in run-time code of the expansion that produced them, through macros that call macros, and their own position otherwise; the column unit is Q153's 1-based UTF-8 byte offset. (§3.5, Q153)

### std/meta, strings, embed, layout

27. Every function of `spec/lib/meta.md` §5.1 to §5.8 is implemented as an intrinsic bound by unit and name, with its error codes (E308, E511, E600, E603, E605, E606, E607, E608, E609): `kind_of`, `type_name`, `offset_of`, `fields_of`, `variants_of`, `params_of`, `uses_param`, `static_assert`, `embed`, `embed_str`, `column`, `text_of`, `concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident`, `token_kind`, `children`, `ident_text`, `literal_text`. `fields_of` returns private fields only in the unit that declares the type. A bodiless intrinsic with no implementation is an error when the unit is built.
28. A computed `str` or `[N]u8` that reaches run-time code becomes an HIR byte-array node (static array, `str(static)` with no NUL) with no length limit beyond fuel; `Field`, `Variant`, `Param`, `type`, `token`, `prop` and aggregates holding them are compile-time-only. (§3.2, Q147, Q168)
29. `embed`/`embed_str` read only regular files inside the permitted roots (directory of the file holding the outermost run-time call, then `-I`, never system directories, plus `--embed-allow`), respect `--embed-max` (default 16 MiB), report E610 to E613, and record resolved root, relative path, length and SHA-256. (Q145, §5.4)
30. `sizeof(T)`, `alignof(T)` and `meta.offset_of` in compile-time positions use the layout model of the target configuration for primitives, pointers, slices, `str`, arrays, tuples, structs and unions (fields never reordered, C rules, Q63 pragmas); each use records a layout check for the emitter (Q146); an abstract `T` is E609.
31. `std/target` constants (`ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `HOSTED`, `DEBUG`, `HAS_*`) are intrinsic constants supplied from the target configuration; the host preset is the default; any override changes the configuration hash. (`spec/lib/target.md` §3, §5, Q158)

### cinclude

32. `cinclude` runs the configured C compiler's preprocessor with the same `-I`, `-D`, `-U` and predefined macros as the C compiler that builds the output, translates declarations by the type mapping of §13.2/§13.3 (typedef names kept, tags become `struct_X`/`union_X`/`enum_X`, transparent foreign aggregates, opaque types for incomplete types, bit-fields and flexible array members, enums as their integer type with `const` enumerators), and translates object-like macros by Q67 (integer constant expressions, one string literal, float constants folded). Other macros are not translated and naming one is an error that names the macro, its header and the libsafec wrapper. (§3.3, §13.3, Q65, Q67, Q74)
33. The cinclude record keeps the `#include` form and order for the emitter and the identity of the C compiler plus the SHA-256 of its predefined-macro set; a different compiler or macro set makes the interface stale. (Q65, Q158)

### Process

34. `make -C compiler test` runs under `-fsanitize=address,undefined` with `-Werror`; the driver exits 0 when all checks pass, 1 when a check fails, 2 for input errors (`spec/rules.md` D.2).
35. Every code E116, E117, E200 to E213, E308, E404, E511, E600 to E613 has at least one `err_*` test; every Annex A row Q2, Q45, Q58, Q65, Q67, Q74, Q86, Q98, Q102, Q110, Q111, Q113, Q118, Q128, Q145, Q147, Q152, Q153, Q157, Q158 (resolution and interface parts), Q167, Q168, Q175, Q181 appears in `tests/qrows.txt`.
36. `compiler/docs/interface-format.md` and the M2 entries of `compiler/docs/spec-issues.md` are written (Open questions below).

## Design / Approach

### Where M2 sits

```
M1 AST (immutable, token trees kept for quote bodies and untaken when branches)
  │  ast_view.h  (M2 helpers over M1's Node: slot accessors per NodeKind, hygiene derivation)
  ▼
Sema (sema.c)  ── per program: arena, interner, srcmap, diags, options, tcfg, module table, hyg table
  │
  ├─ modules.c ── search order, canonical path, include-once, cycle, build order (build_order.c)
  │     └─ interface (.sci): sci_write/sci_read/stale/exports ── importers see Exports, never source
  │
  ├─ resolve_unit.c ── pass 0 names, pass 1 items in source order, pass 2 bodies
  │     hir_build_{ty,expr,stmt,pat,item,fn}.c  AST ─▶ HIR with HirDef/HirScope resolution
  │     resolve_path.c  a.b rules, aliases, E200/E203/E204;  scope.c  single namespace + hygiene key
  │     demand.c  Q118 state machine, E606
  │
  ├─ ct/  interpreter over HIR (value, arith, interp_*, fuel), expand_{when,call}, quote/splice/hyg,
  │       meta_*, embed/sandbox, layout, intrinsic registry        ◀── hooks in Sema (SemaHooks)
  │
  └─ cinclude.c ── cc -E, C declaration parser, type/macro mapping ─▶ foreign HirDefs
```

M2 is a library plus the first CLI (`safec check`, `safec compile`). The resolver never calls the interpreter directly: it calls `Sema.hooks`, filled by `ct_install` (`src/ct/ct_install.c`). That keeps stage M2b buildable and testable without CT, and lets M2b and M2f run in parallel.

### Unit processing and the demand mechanism (Q118)

`unit_process` runs three passes over one parsed file.

- **Pass 0, names.** Collect every top-level item name from the AST into `unit->later` (name → position). Nothing is declared yet. This only serves diagnostics: a name used by compile-time code before its declaration gets E200 plus the "source order" note (Requirement 6).
- **Pass 1, items in source order.** For each item: declare its name in the unit scope (E201/E209/E210 checks), apply item pragmas, import modules, and run item-level compile-time forms: `when` (selected branch parsed from tokens and processed recursively, same scope), item-level `fn @` calls (expansion list processed recursively), `include`/`cinclude`. Signatures are built on demand: `demand(def, NEED_SIG)` builds the HirTy of parameters, results and fields.
- **Pass 2, bodies and initializers in source order.** Build HIR bodies, expand body-level and initializer-level `fn @` calls and `when` forms in place, resolve names with whole-unit visibility (so mutually recursive run-time functions work). `fn @` bodies are built in pass 1 at their declaration, which is how an unresolved name in a never-called `fn @` is found (Requirement 14).

`demand(sema, def, need, at)` moves a def through `DS_DECLARED → DS_SIG_RESOLVING → DS_SIG_DONE → DS_BODY_RESOLVING → DS_BODY_DONE` and, for constants, `DS_EVALUATING → DS_VALUE_DONE`. Meeting a def in a `*_RESOLVING`/`DS_EVALUATING` state is E606; the diagnostic prints the demand stack from `Sema.dstack`. M3 adds `NEED_TYPE` through `hooks.item_type`; M2 stops at names.

**Visibility rule (spec gap, Open question 1).** Names visible to a body or initializer are those of the unit at the time it is first built. A `fn @` body or `const` initializer demanded in pass 1 sees items declared so far; the same one first built in pass 2 sees the whole unit. The result is deterministic because pass order is source order, and the E200 note tells the user why.

### HIR

HIR in M2 is "the AST with resolved names": one `HirDef` per declaration, `HirScope` chains, `HirTy` for type expressions and `HirExpr`/`HirStmt`/`HirPat` that point at their `HirDef`s. It keeps surface forms (`or`, `?`, `for`, operators) because desugaring needs types; M3 adds `const Type *ty` values and the desugaring pass, M4 the generic parameter and constraint fields. Forms whose meaning belongs to later milestones (`scope`/`start`/`spawn`/`select`, dyn literals, quantifiers, `asm`) are `HX_OTHER` nodes with resolved children. `ty` fields exist now, so M3 is additive.

Everything an expansion creates (HIR, scopes, tokens, values) lives in the unit arena; nothing is freed before the unit finishes.

### Scopes, the single namespace and hygiene

`HirScope { parent, kind, Map<(Sym,hyg) → HirDef*>, seq }`. Kinds: `SK_PRELUDE`, `SK_UNIT` (items, qualifiers and the unqualified-import table), `SK_FN` (parameters, generic parameters), `SK_BLOCK`, `SK_MEMBERS` (variants, methods, fields of a type; not part of the lookup chain). Each `HirDef` gets a monotonic `seq`; `scope_lookup(sc, name, hyg, seq_limit)` ignores defs declared after `seq_limit`, which a lazily parsed `when` branch inside a `fn @` needs (it must not see locals declared after the `when`).

Lookup walks block, function, unit, imports, prelude. The no-shadowing rule applies to the whole chain, including prelude names for locals (Open question 5). `scope_declare` returns the clashing def so the caller reports E201 with a note at the first declaration.

Hygiene is a stamp derived from M1's origins. Every expansion creates one `Origin` (`ast_origin_new`: quote span, call span, parent origin, macro name) and one `HygEntry` side record keyed by the same `OriginId` (the `fn @` def, its definition-site scope, the outermost run-time call position, a serial). Nodes copied from a quote get that `org`; nodes spliced from the call site keep their own. `hyg_of(sema, node)` returns the stamp: walk the chain `org, parent, …` and return the first origin whose `quote` span contains the node's span (the node was written by that quote); if none does, the node was written in source or came from a splice and the stamp is 0. The stamp is cached per `NodeId` and stored as `hyg` in `HirDef`, `HirExpr`, `HirTy`, `HirPat`, `HirStmt`. Nested expansions work because an argument token written in an outer quote is still contained in the outer quote's span. Rules, all implemented in `scope.c` and `resolve_path.c`:

- A binder is keyed by `(name, hyg)`. A reference with stamp `h` first looks for a binder with the same key in the scope chain.
- If `h != 0` and no such binder exists, the name is free: resolve it in the **definition-site scope** of the stamp's `fn @` (its unit scope plus prelude, never the call site's locals). From another unit only `pub` items are reachable (E204 otherwise).
- Identifiers that arrive through `$name` or `meta.ident` keep the stamp of their origin (0 for call-site source tokens), so spliced binder and spliced use match by spelling, and an item declared with a stamp-0 name binds in the calling unit (Q152). An item declared with a quote-written name gets `DF_HYGIENIC` and is keyed `(name, hyg)`; the caller cannot name it.
- A block literal passed as a token is an ordinary closure literal spliced into the quote; its parameter binder has the call-site stamp, so a quote-written reference `item` cannot be captured by it. No inlining is needed: `$block(_x)` is the call of a closure expression.

The safety context of Q58 is the same stamp: M5 compares the stamp of an unsafe operation with the stamp of its enclosing `unsafe` block.

### Modules, search and build order

`modules.c` implements §3.3 once: `modules_find(sema, from_file, name, form, is_c) → ModFind{path, root, relpath, tried[]}` and `modules_load`. A module has a canonical real path (so include-once and cycles are decided on real paths, fixing prototype gap 12), a `relpath` (the string `file()` returns and the `.sci` stores), the root through which it was found, and a state (`LOADING` for cycle detection, `DONE`). The directory of `std` is the first system directory; `--std-dir` overrides it. `-I` order is preserved.

Importing never reads source: `modules_import(unit, mod, alias)` calls `build_order.c: ensure_current(mod)`, which reads the `.sci`, applies the staleness rule and, if needed, compiles the module first (the same pipeline, recursively, with the same cycle check) and re-reads the new `.sci`. The importer then gets `Exports` (see Interfaces) built from the interface: `HirDef` stubs for the `pub` declarations, the private names as `DF_HIDDEN` stubs (for E204), and for each exported `fn @` a definition-site scope rebuilt from the interface. In stage M2b, before `.sci` exists, `Exports` is built from the imported `HirUnit` in memory (`SEMA_SHORTCUT_IMPORTS`); stage M2c removes the shortcut and its test proves no source is read.

### Interfaces (`.sci`)

A versioned s-expression text file, one record per line, in a fixed order, so it is diffable and byte-stable. Strings are escaped, paths are `relpath`, hashes are lowercase hex SHA-256. Sections:

```
(sci 1)
(unit "geom/shapes.sc" (src "…") (provided no) (dynamic no))
(config (hash "…") (target "linux-x86_64") (cc "gcc 13.2.0") (macros "…") (fp-flags "-ffp-contract=off") (test no) …)
(import "std/vec.sc" (alias none) (found (root sys) (rel "std/vec.sc")) (sci "…"))
(hidden NAME KIND) …                                   ; private top-level names, for E204
(const pub N (ty …) (val (int usize 4)))               ; value present when compile-time evaluable
(struct pub Point (pragmas packed) (generics …) (field pub x (ty (prim f32))) …)
(enum …) (union …) (alias …) (fn …) (method …) (foreign …)
(ctfn pub derive_eq (params …) (ret …) (body (origin "geom/shapes.sc" 12 1) "fn @derive_eq …"))
(embed "assets/f.bin" (root 0) (len 12) (sha "…"))
(cinclude "stdlib.h" bare (path "/usr/include/stdlib.h") (sha "…"))
```

Reserved, written empty or absent by M2 and filled by later milestones: `sat`, `law`, `inline`, `summary`. A reader skips an unknown `(x-…)` record and rejects an unknown `(sci N)`. `ctfn` records carry the item's source text with its original line and column padded (leading newlines and spaces) so a re-parse reports original positions (AC-18.4); the same record exists for each `const` and `fn @` that a `fn @` body reaches (the "ct closure", Open question 3). Types are written as `(prim i32)`, `(name "unit.sc" Name args…)`, `(ctor ref life T)`, `(array N T)`, and so on, and read back to `HirTy`.

### The interpreter

Over HIR, a tree walker with explicit frames (`CtFrame { slots[], fn, call_pos }`); locals have fixed `slot` indices assigned by the HIR builder, so lookups are array reads (the prototype's name lookup by string is dropped). Frames grow dynamically for locals introduced by a lazily built `when` branch.

`CtVal` kinds: `void`, `int` (width 0 = untyped, 8/16/32/64, `usize`/`isize` and `c_*` widths from `tcfg`, signedness), `bool`, `char`, `str`, `bytes` (compact `[N]u8`), `array`, `tuple`, `struct`, `enum`, `slice` (a view), `type` (an `HirTy *`), `token` (parsed node or token run, category, stamp), `prop` (reserved). Untyped literals compute in 64 bits and a result that does not fit is E601 ("annotate the type"). When M3 gives `HirExpr.ty`, the width comes from it through `hooks.expr_width`, the one change M3 makes here.

Fuel: one step per HIR expression or statement node evaluated plus the library costs of meta.md §5.7/§5.8 (one per call plus one per 64 bytes). Budget per outermost evaluation (an item-level call, a `when` condition, a constant, an `eval`). Exhausting it, or a 257th nested frame, is E600; the diagnostic names the function and gives steps used. All traps (E601) carry a call-path note per frame.

A `fn @` call evaluates its arguments by parameter kind: refinements (`token`, `expr`, `stmt`, `decl`, `type`, `ident`, `pattern`, `block`) get syntax (the call-site AST node, wrapped as a `token` value with the call-site stamp) after a category check (E605); `T: type` receives a resolved `HirTy` (or the caller's `type` value when the argument is itself a `type` parameter, rules.md §B.1); every other parameter is evaluated with the interpreter in the caller's environment, which in run-time code means constants only (E511 otherwise).

### Quote, splice and expansion

A quote body is an `NK_TOKTREE` kept by M1. `quote.c` parses it with `parse_tokens(ast, slice, cat, 0, opts)` once per `(quote node, category)`, producing a template tree in which `$x` is an `NK_SPLICE` node (or a sequence element in a list position); the template is cached on the quote's HIR node. `splice.c` instantiates it with M1's `ast_splice_subst` (`src/syntax/ast.h`): it deep-copies the template with fresh ids and `org` set to the new expansion, replacing each `NK_SPLICE` by the bound node (an `expr`/`type`/`stmt` argument node as it is, keeping its own `org`), an integer or string constant by a literal node parsed from a virtual buffer (`parse_buffer`), an `ident` by an identifier node of the virtual file, and in a list slot a `[]token` value by its elements in place, with the empty-splice rules of §3.5 applied by `seqsplice.c`. A parenthesised spliced `expr` keeps `NF_PAREN` so precedence is preserved. The result is handed to the HIR builder in the call-site scope, in the position that asked (item list, statement list, expression, type, pattern, block). `expand_call.c` is the one entry for all positions; `expand_when.c` the one for `when`. After an error, an expansion yields an `HX_ERR` node (or no items), the unit continues, and M3 suppresses cascades (fixes prototype gap 9).

### std/meta, embed, layout

`meta_types.c` works on `HirTy`/`HirDef` (names resolved, no inference): `kind_of` classifies the resolved head, `type_name` prints the resolved head with arguments (aliases transparent), `fields_of`/`variants_of`/`params_of` read the declaration, with the visibility rule of meta.md §5.2 judged by the unit of the call site (Open question 16), `offset_of`/`sizeof`/`alignof` go through `layout.c`. Type equality in the interpreter is structural on `HirTy` after alias expansion; M3 replaces it with `Type` identity through a hook. `embed.c` + `sandbox.c` resolve roots, call `realpath`, require a regular file inside a root, enforce `--embed-max`, read the bytes, hash them with the base SHA-256 and add an `EmbedRec` to the unit; the value is a `bytes` result (no per-byte fuel, meta.md §5.4). `ct_materialise.c` turns a `str` or `bytes` result that reaches run-time code into an `HX_CTBYTES` node.

### cinclude

`cinclude.c` orchestrates; `cc_run.c` spawns the C compiler (`posix_spawn`, no shell) with `-E` over a one-line temporary source that holds the include in the same form (`#include <f>` or `"f"`), twice: for declarations (`-E -P` with line markers kept so each declaration knows its header) and for macros (`-dM`, then a probe file `NAME` per candidate object-like macro to get its full expansion). `cdecl_*` is a small C declaration parser over preprocessed text (typedef, struct/union/enum with bodies, function prototypes, extern variables; GNU attributes, `__extension__`, `_Static_assert`, asm labels and function bodies are skipped), `cdecl_ice.c` evaluates C integer constant expressions with the target's C semantics, `cmap_types.c` and `cmap_decls.c` apply the §13.2/§13.3 mappings and build foreign `HirDef`s (flag `DF_CINCLUDE`, exact C names), `cmacro.c` applies Q67. The macro-set hash is the SHA-256 of the sorted `-dM` output of an empty source under the same flags; `cc_info.c` also reads the compiler identity from `--version`. The prototype's `join`/`dir_of`/`canon` helpers (`ct.c:51-137`) are replaced by `fsutil.c` with real paths.

### What carries over from the prototype

| Prototype | Used for | Not carried |
|---|---|---|
| `vm.c` fuel and tick (`tick`, `MAX_FRAMES`), integer width coercion (`coerce`, `narrow`, `trunc_bits`), `vm_error` call-path format | `fuel.c`, `arith.c`, `calltrace.c` (same notes: message, `in @f (file:line)`, `from main`) | tree walk by name, `longjmp`-only errors (kept inside the interpreter, converted to a diagnostic and unit continuation at the expansion boundary), untyped i64/u64 pair |
| `ct.c` expansion modes `M_EXPR/M_STMT/M_ITEM`, `cat_accepts` | `expand_call.c` result kinds and E605 | `include` pasting (`include_file`), lexical `canon` |
| `vm.c` `Org` (qfile, qline, cfile, cline) | `HygEntry` | the lack of renaming (gap 5) |
| m4 tests | ported, see Execution plan | `inc/` paste semantics |

### Testing strategy

- **Unit tests** (`tests/unit/test_*.c`): one per library file group (scope, modules, pragma, prelude, demand, sexp, sci round trip, stale, arith, value, fuel, token, cdecl lexer/parser/ICE, cmap, cmacro, tcfg, hyg, map, sha256, fsutil, proc).
- **Area tests** run by M0's `tests/run.sh` over `tests/{resolve,modules,sci,ct,quote,meta,embed,cinclude}/`, each with a `mode` file (`check`): `ok_*.sc` must exit 0; `err_*.sc` carry `// expect: E200 line 7` (notes through M0's directives); golden cases carry `// dump: hir|expanded|sci|consts` and compare to `NAME.KIND` goldens (`--update` rewrites); a directory with `main.sc` is a multi-file case (`// args:`, `// expect:`). `// flags:` adds options; `// q: Qnnn` tags Annex A rows. Waivers go in `tests/qrows.d/m2.txt` only.
- **Script tests** (`tests/scripts/test_*.sh`, mode `script` under the same runner): staleness, determinism, no-source-reads (`--trace-io`), exit codes.
- Test program text follows `spec/grammar.md`, not the prototype's syntax (`$list.length` etc. become the spec forms).

## Interfaces

### Headers M2 owns

`src/sema/`: `hir.h`, `sema.h`, `diag_codes.h`, `scope.h`, `modules.h`, `resolve.h`, `interface.h`, `cinclude.h`, `cdecl.h` (internal to the C parser), `prelude.h`, `tcfg.h`, `fsutil.h`, `proc.h`, `ast_view.h`. `src/ct/`: `value.h`, `ct.h`, `hyg.h`. `src/driver/cmds.h`. `src/base/` additions (only if M0 has not added equivalents): `vec.h`, `map.h`, `hash.h`. Source files that implement them are in the stage tables.

### `ast_view.h` and the assumptions from M1

`src/sema/ast_view.h` holds M2's helpers over M1's `ast.h` (`docs/plans/compiler-m1-front-end.md`, Interfaces): one named accessor per slot M2 reads (`fn_params(n)`, `fn_body(n)`, `import_path(n)`, `when_cond(n)`, …, from the slot table `ast_kinds.def`), `hyg_of`, and `node_is_item(n)`. All M2 code uses these names, so a change of slot layout in M1 touches one file.

- **Assumed from M1 (as planned there):** `Ast`, `Node` with public fields (`kind`, `aux`, `flags` `NF_*`, `id`, `org`, `span`, `name`, `val`, `a..e`, `list`, `list2`, `pragmas`, `toks`), `NodeKind` `NK_*` (including `NK_IMPORT`, `NK_PATH`, `NK_DOT`, `NK_CALL`, `NK_TYPE_ARG`, `NK_WHEN`, `NK_QUOTE`, `NK_TOKTREE`, `NK_SPLICE`, `NK_SEQ`), `NodeId` unique across the `Ast` (one `Ast` per compilation, owned by `Sema`), `Origin`/`OriginId` (`ast_origin_new`, `ast_origin`), `ast_splice_clone`, `node_pos`, `node_call_pos`, `ast_diag`, `ast_children`, `ast_visit`, `parse_file`, `parse_buffer` (virtual files, used for re-materialised `fn @` bodies and computed text), `parse_tokens(ast, v, n, cat, org, opts)` with `ParseCat` (`PC_ITEMS`, `PC_STMTS`, `PC_EXPR`, `PC_TYPE`, `PC_PATTERN`, `PC_BLOCK`, `PC_IDENT` and the list categories), `ParseOpts.compiler_unit`, `TokSlice`, `lex_file`, `lit_*` helpers, E116 and E117 raised by the parser.
- **Consumed from M1 (added to M1 by the reconcile, task A23):** `ast_splice_subst(Ast *, const Node *tmpl, OriginId org, const SpliceBind *binds, size_t n)`: like `ast_splice_clone`, but each `NK_SPLICE` named in `binds` is replaced by the given node or node list, inserted untouched (own ids and `org`). No token-level fallback is needed. M1 also already registers the `parse` Stage and `--parse-only`/`--dump-ast`/`--dump-tokens`; M2 does not re-add them.
- **Assumed from M0 (`compiler-m0-scaffold.md`):** `base/vec.h`, `map.h` (insertion-ordered), `hash.h` (SHA-256 `sha256_hex`, 64-bit hashes), `strbuf.h`; `diag_add` returning `DiagId`, `diag_note(d, id, pos, fmt, ...)` attaching notes to their error (so sorting never detaches them), codeless lints through `diag_lint`; the driver skeleton (`main.c`, `options.c` flag table, `pipeline.c` Stage table, `session.h`) to which M2 only adds rows and command files; `tests/run.sh` with area `mode` files, `tests/lib/mode.sh` (one designated M2 task edits it), `tests/qrows.d/m2.txt` for waivers; `mk/*.mk` fragments (no `Makefile` edits).

- **Provided to later milestones:** `hir.h` (M3 fills `ty`, adds desugared node kinds; `HirItem`/`HirLocal` are aliases of `HirDef`), `sema.h` demand and hooks (M3 `item_type`, `expr_width`; M4 requirements through the same demand states), `ct.h` (`ct_eval_const` for array lengths and type arguments, rules.md G.5), `interface.h` (section registry below), `value.h` (M4 const generics, M7 `prop`). Named entry points that other plans call (signatures in the headers below; one line each where not shown):
  - resolution: `res_assoc(Sema*, const HirTy *head, Sym name)` (aliases Q175, primitives, `gc`/`str` constructors), `hir_item_unit(const HirDef*)`, pub flags `DF_PUB`/field `DF_PUB`, pragma bits `PR_NO_COPY`/`PR_NON_EXHAUSTIVE` on `agg.pragmas`/`en.pragmas`, non-generic `DK_SATISFY` defs with argument `HirTy`s and op bindings, `unit_imports(const HirUnit *from, const HirUnit *to)`;
  - prelude: `prelude_load(Sema*)` loads the provided units `prelude/{core,reqs,builtins,ints,floats,cmp,index,laws,c99}.sc` (a missing file is skipped until M4 writes it), `--prelude=FILE` override, `WellKnown` name table (`wk_get(Sema*, WkId)`), `unit_is_compiler_provided(const HirUnit*)`, `unit_in_std_dir(const HirUnit*)`, toolchain root `$SAFEC_HOME` with `compiler/std/` as the std search dir;
  - units: `HirUnit.dynamic` (first-item `pragma(dynamic)`), `HirUnit.test_mode`;
  - compile time: `ct_eval_u64(Sema*, const HirExpr*, uint64_t *out)`, `ct_register_intrinsic(const char *name, CtIntrinsicFn)` (body-less `fn @`, used by M10 `json.lit`), `ct_splice_source(Sema*, const char *text, ParseCat, Pos at)`, `ct_gensym(Sema*, const char *hint)`, `ct_call(Sema*, const HirDef *fn, const CtVal *args, size_t n)` which may return `token` values (M7 user prop constructors, `by check`);
  - interfaces: `iface_load(Sema*, const char *path)`, `iface_config_hash(const TargetCfg*)` (the ONE configuration-hash implementation; M6 and M8 call it), `iface_register_kind(const char *section, IfaceWriteFn, IfaceReadFn)`, law status and body-hash records for M7 (`@laws`);
  - layout: compile-time `sizeof`/`alignof`/`offset_of` call M6's `layout_type` through a `LayoutTypeOps` adapter that M3 supplies; until M6a is merged `layout.c` uses a stub covering primitives, arrays and structs of them (ordering: M6a before the M2e layout tasks, otherwise the stub stays and e-stage layout goldens are limited to those types).

### `.sci` section registry

Every interface section has one owner; unknown sections are preserved byte for byte on rewrite so a unit compiled by an older stage keeps later milestones' data. Canonical names: `@config` (M2: target configuration and its hash), `@decls` (M2: exported declarations), `@sats` and `@inline` (M4: satisfactions with full argument tuples, C.5 inline bodies; M6 reads `@inline`), `@laws` (M7: law status, body hashes), `@fnsum` (M6: per-function summary data model; M8 adds capability bits), `@defs` (M8: defined C names). A milestone adds a section only through `iface_register_kind`.

### `src/sema/hir.h` (core)

```c
#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"

typedef struct Node Node;  typedef struct Ast Ast;   /* syntax/ast.h (M1) */
typedef struct Type Type;                       /* sema/types.h, M3 (hash-consed, const Type*); NULL until then */
typedef struct HirDef HirItem;                  /* consumer alias: an item is a HirDef with an item DefKind */
typedef struct HirDef HirLocal;                 /* consumer alias: DK_LOCAL / DK_PARAM HirDef */
typedef struct CtVal CtVal;                     /* ct/value.h */
typedef struct HirUnit HirUnit;   typedef struct HirDef HirDef;   typedef struct HirScope HirScope;
typedef struct HirTy HirTy;       typedef struct HirExpr HirExpr; typedef struct HirStmt HirStmt;
typedef struct HirPat HirPat;     typedef struct HirBlock HirBlock;  typedef struct Module Module;

typedef enum DefKind {
    DK_NONE, DK_PRIM, DK_CTOR,                  /* builtin primitive types, builtin type constructors (ref mut own gc ptr slice slice_mut str dyn_*) */
    DK_STRUCT, DK_ENUM, DK_UNION, DK_ALIAS, DK_VARIANT, DK_FIELD,
    DK_FN, DK_CTFN, DK_METHOD, DK_FOREIGN_FN, DK_FOREIGN_TYPE,
    DK_CONST, DK_VAR, DK_REQ, DK_REQ_OP, DK_SATISFY, DK_LAW, DK_TEST,   /* DK_REQ.. recorded opaquely until M4/M7 */
    DK_MODULE,                                  /* qualifier from use n = include/cinclude */
    DK_LOCAL, DK_PARAM, DK_TPARAM, DK_CPARAM, DK_LPARAM, DK_LABEL
} DefKind;

enum {  /* HirDef.flags */
    DF_PUB = 1, DF_UNSAFE = 2, DF_DIVERGES = 4, DF_INTRINSIC = 8, DF_PRELUDE = 16,
    DF_FOREIGN = 32, DF_CINCLUDE = 64, DF_HYGIENIC = 128, DF_GENERATED = 256,
    DF_MUTABLE = 512, DF_COMPTIME_ONLY = 1024, DF_REST = 2048, DF_EXPORT_C = 4096, DF_HIDDEN = 8192
};
enum { PR_PACKED = 1, PR_ALIGN = 2, PR_NON_EXHAUSTIVE = 4, PR_NO_COPY = 8, PR_COMPTIME_TYPE_ARGS = 16, PR_DYNAMIC = 32 };

typedef enum DefState { DS_DECLARED, DS_SIG_RESOLVING, DS_SIG_DONE, DS_BODY_RESOLVING,
                        DS_BODY_DONE, DS_EVALUATING, DS_VALUE_DONE, DS_ERROR } DefState;

typedef struct { HirDef **v; uint32_t n; } HirDefs;
typedef struct { HirTy **v; uint32_t n; } HirTys;
typedef struct { HirExpr **v; uint32_t n; } HirExprs;
typedef struct { HirStmt **v; uint32_t n; } HirStmts;

typedef struct { HirDefs params; /* DK_TPARAM/CPARAM/LPARAM */ struct HirConstraint { HirDef *req; HirTys args; Pos pos; } *where; uint32_t nwhere; } HirGenerics;

struct HirDef {
    DefKind kind; uint32_t flags; DefState state;
    Sym name; Pos pos; uint32_t hyg; uint32_t seq;     /* seq: declaration order in its scope */
    HirUnit *unit; HirDef *parent;                         /* parent: enclosing type for variant/field/method, fn for param/local */
    const Node *ast;                                /* NULL for builtins and interface stubs */
    const Type *ty;                                            /* M3 */
    uint32_t slot;                                     /* DK_LOCAL/DK_PARAM: frame slot */
    union {
        struct { HirGenerics gen; HirDefs fields; HirScope *members; uint32_t pragmas; uint64_t align; } agg;   /* struct, union */
        struct { HirGenerics gen; HirDefs variants; HirScope *members; uint32_t pragmas; } en;
        struct { HirTys payload; uint32_t tag; } variant;
        struct { HirTy *ty; } field;
        struct { HirGenerics gen; HirTy *target; HirDef *head; } alias;    /* head: first non-alias def, set on SIG_DONE */
        struct { HirGenerics gen; HirDefs params; HirTy *ret; HirDef *self_ty; HirBlock *body;
                 uint32_t nslots; const char *cname; Sym ctor_of; } fn;       /* FN, CTFN, METHOD, FOREIGN_FN */
        struct { HirTy *ty; HirExpr *init; const CtVal *cval; } cnst;            /* CONST, VAR */
        struct { Module *mod; struct Exports *exp; } mod;
        struct { HirTy *ty; } local;
    } as;
};

typedef enum HirTyKind {
    HT_ERR, HT_NAME,        /* def + args: prim, struct/enum/alias/ctor application (ref(a, T), &T and ^T are ctor ref/mut) */
    HT_ARRAY,               /* [N]T : len + elem */
    HT_SLICE, HT_TUPLE, HT_FN, HT_RESULT /* T or E */, HT_CONST /* const T */,
    HT_PARAM,               /* def is DK_TPARAM */
    HT_LIFE,                /* def is DK_LPARAM, or NULL for static */
    HT_HOLE, HT_VALUE       /* HT_VALUE: a const-expression argument */
} HirTyKind;
struct HirTy { HirTyKind kind; Pos pos; uint32_t hyg; HirDef *def; HirTys args; HirTy *inner; HirTy *inner2; HirExpr *len; const Node *ast; const Type *ty; };

typedef enum HirExprKind {
    HX_ERR, HX_INT, HX_FLOAT, HX_STR, HX_CHAR, HX_BOOL, HX_NULL, HX_DURATION,
    HX_LOCAL, HX_DEF,       /* resolved name of a local, or of an item/variant/foreign name */
    HX_QUAL,                /* resolved m.item or Type.member; def + via_alias */
    HX_MEMBER,              /* value.name, field or method decided by M3 */
    HX_TYPE,                /* a type used as a value or argument (neutral term elaborated as type) */
    HX_UNARY, HX_BINARY, HX_CAST, HX_INDEX, HX_SLICEOP, HX_CALL, HX_CLOSURE,
    HX_ARRAY, HX_STRUCTLIT, HX_TUPLE, HX_BORROW, HX_DEREF, HX_OR, HX_ORELSE, HX_TRY,
    HX_IF, HX_MATCH, HX_BLOCK, HX_SIZEOF, HX_ALIGNOF,
    HX_QUOTE,               /* only inside fn @ bodies: token tree + cached templates */
    HX_CTVAL,               /* compile-time value produced by expansion or eval */
    HX_CTBYTES,             /* computed str / [N]u8 materialised as a static array (Q168) */
    HX_OTHER                /* forms resolved by name only; AstKind kept in .other */
} HirExprKind;
struct HirExpr { HirExprKind kind; Pos pos; uint32_t hyg; const Node *ast; const Type *ty;
               HirDef *def; HirDef *via_alias; Sym name; uint32_t op; HirExpr *a, *b, *c; HirExprs list;
               HirTy *tyarg; HirBlock *block; const CtVal *cval; uint32_t other; };

typedef enum HirStmtKind { HS_EXPR, HS_LET, HS_ASSIGN, HS_RETURN, HS_IF, HS_WHILE, HS_FOR, HS_MATCH,
                         HS_BREAK, HS_CONTINUE, HS_DEFER, HS_UNSAFE, HS_GOTO, HS_LABEL, HS_BLOCK,
                         HS_ITEM, HS_WHEN_CT /* lazy when inside fn @ */, HS_OTHER } HirStmtKind;
struct HirStmt { HirStmtKind kind; Pos pos; uint32_t hyg; const Node *ast; HirExpr *e; HirExpr *init; HirPat *pat;
               HirTy *ty; HirBlock *then, *els; HirStmts *kids; HirDef *def; uint32_t op; struct HirWhen *when; };
struct HirBlock { HirScope *scope; HirStmts stmts; HirExpr *tail; Pos pos; };
typedef enum HirPatKind { HP_ERR, HP_WILD, HP_BIND, HP_LIT, HP_VARIANT, HP_CONST, HP_TUPLE, HP_STRUCT, HP_OR, HP_RANGE, HP_REF, HP_OTHER } HirPatKind;
struct HirPat { HirPatKind kind; Pos pos; uint32_t hyg; const Node *ast; HirDef *def; HirExpr *lit, *lit2; HirPat **kids; uint32_t n; const Type *ty; };

struct HirUnit {
    Module *mod; FileId file; const Node *ast;
    HirScope *scope;                       /* SK_UNIT */
    HirDefs items; HirDefs hidden;           /* declaration order; private names for the interface */
    struct { Sym name; Pos pos; } *later; uint32_t nlater;     /* pass 0 */
    uint32_t pragmas; bool provided;     /* compiler-provided unit */
    struct EmbedRec *embeds; uint32_t nembeds;
    struct CincRec *cincs; uint32_t ncincs;                    /* cinclude records in source order (Q65) */
    struct LayoutChk *layouts; uint32_t nlayouts;               /* Q146 */
    struct ImportRec *imports; uint32_t nimports;
    bool failed;
};

HirDef  *hdef_new(Sema *, DefKind, Sym name, Pos, HirUnit *);
HirTy   *hty_new(Sema *, HirTyKind, Pos);
HirExpr *hexpr_new(Sema *, HirExprKind, Pos);
const char *hty_str(Sema *, const HirTy *, char *buf, size_t n);   /* diagnostics print form, aliases transparent */
HirDef  *hty_head(const HirTy *);                                      /* head def after alias expansion */
void   hir_dump_unit(Sema *, const HirUnit *, FILE *);               /* stable text, golden tests */
```

### `src/sema/sema.h`

```c
typedef struct SemaOpts {
    const char **incdirs; uint32_t nincdirs; const char *std_dir; const char *out_dir;      /* out_dir: .sci location, NULL = beside the source root */
    const char *cc; const char **cflags; uint32_t ncflags;                                 /* cinclude and cfg hash */
    const char **defs; uint32_t ndefs; const char **undefs; uint32_t nundefs;               /* -D / -U */
    const char **embed_allow; uint32_t nembed_allow; uint64_t embed_max;                    /* default 16 MiB */
    uint64_t fuel; bool no_rebuild, test_mode, trace_io, json;
    struct TargetCfg *tcfg;                                                                 /* NULL = host preset */
} SemaOpts;

typedef struct SemaHooks {                    /* filled by ct_install (M2d) and later by M3 */
    int  (*eval_when)(Sema *, const Node *when, HirScope *, uint32_t seq, bool *take);
    int  (*expand)(Sema *, struct Expansion *x);                     /* any fn @ call in any position */
    int  (*eval_const)(Sema *, HirDef *cnst, const CtVal **out);       /* lazy, cached, E606 */
    int  (*eval_len)(Sema *, const HirExpr *, uint64_t *out);          /* array length, type argument */
    int  (*item_type)(Sema *, HirDef *);                               /* M3: NEED_TYPE */
    int  (*expr_width)(Sema *, const HirExpr *, int *bits, bool *sgn); /* M3 */
} SemaHooks;

typedef enum Need { NEED_DECLARED, NEED_SIG, NEED_BODY, NEED_VALUE, NEED_TYPE } Need;

Ast   *sema_ast(Sema *);                               /* the one Ast of the compilation (NodeIds unique across units) */
Sema  *sema_new(const SemaOpts *);                     /* installs hooks via ct_install */
void   sema_free(Sema *);
HirUnit *sema_load_main(Sema *, const char *path);       /* parse + unit_process */
int    demand(Sema *, HirDef *, Need, Pos at);           /* 0 ok; E606 reported and nonzero on a cycle */
void   sema_diag(Sema *, Severity, unsigned code, Pos at, uint32_t hyg, const char *fmt, ...);
                                                       /* hyg != 0 adds both-position notes (AC-18.4) */
```

### `scope.h`, `resolve.h`, `modules.h`

```c
HirScope *scope_new(Sema *, HirScope *parent, int kind);   /* SK_PRELUDE SK_UNIT SK_FN SK_BLOCK SK_MEMBERS */
HirDef   *scope_declare(HirScope *, HirDef *);               /* NULL ok, else the clashing def (caller reports E201) */
HirDef   *scope_lookup(const HirScope *, Sym name, uint32_t hyg, uint32_t seq_limit);  /* chain walk, imports, prelude */
HirDef   *scope_member(const HirScope *members, Sym name);

typedef struct ResolvedPath { HirDef *def; HirDef *via_alias; HirDef *base; uint32_t used; uint32_t kind; } ResolvedPath;
int  resolve_path(Sema *, HirScope *, uint32_t seq, const Node *path, ResolvedPath *out);   /* a.b rules, E200/E203/E204 */
int  unit_process(Sema *, HirUnit *);                    /* passes 0, 1, 2 */
HirTy   *hir_type(Sema *, HirScope *, const Node *);    /* hir_build_ty.c */
HirExpr *hir_expr(Sema *, HirScope *, uint32_t seq, const Node *);
HirBlock*hir_block(Sema *, HirScope *, const Node *);
HirPat  *hir_pat(Sema *, HirScope *, const Node *);
void   hir_items(Sema *, HirUnit *, const Node *const *items, uint32_t n);   /* item list, also for spliced items */

typedef struct ModFind { const char *path, *real, *root, *rel; const char **tried; uint32_t ntried; bool sys; } ModFind;
int     modules_find(Sema *, FileId from, const char *name, int form /*0 bare 1 quoted*/, bool is_c, Pos at, ModFind *out);
Module *modules_load(Sema *, const ModFind *, Pos at);          /* include-once, E202 */
int     modules_import(Sema *, HirUnit *, Module *, Sym alias, bool cinc, Pos at);   /* ensure_current + Exports */
bool    unit_is_provided(const char *rel);                      /* prelude/*, std/meta.sc, std/target.sc, std/setjmp.sc */
```

### `interface.h`

```c
typedef struct Sci Sci;                                     /* parsed interface (sexp tree + typed views) */
typedef struct Exports { HirScope *pub; HirDefs hidden; HirDefs ctclosure; HirScope *defscope; } Exports;
typedef struct StaleWhy { int reason; const char *what; } StaleWhy;          /* SW_SRC SW_IMPORT SW_CFG SW_EMBED SW_INCLUDE SW_CINC SW_MISSING SW_VERSION */

int      sci_write(Sema *, const HirUnit *, FILE *);          /* deterministic */
Sci     *sci_read(Sema *, const char *path, const char *text, size_t len);   /* NULL + diag on error */
Exports *exports_from_sci(Sema *, Module *, const Sci *);
bool     sci_stale(Sema *, const Module *, const Sci *, StaleWhy *why);
int      ensure_current(Sema *, Module *, Pos at);          /* build_order.c: rebuild dependencies first, E202, E404 */
void     sha256_hex(const void *p, size_t n, char out[65]);
void     cfg_hash(Sema *, char out[65]);                     /* tcfg + cc identity + macro hash + fp flags + test mode */
```

### `ct/` headers

```c
/* value.h */
typedef enum CtKind { CV_VOID, CV_INT, CV_BOOL, CV_CHAR, CV_STR, CV_BYTES, CV_ARRAY, CV_TUPLE,
                      CV_STRUCT, CV_ENUM, CV_SLICE, CV_TYPE, CV_TOKEN, CV_PROP } CtKind;
struct CtVal { CtKind k; int8_t bits; bool sgn; union { int64_t i; uint64_t u; bool b; uint32_t ch;
    struct { const char *p; size_t n; } s;                           /* str and bytes */
    struct { const CtVal *v; size_t n; } arr;                         /* array, tuple, slice view */
    struct { const HirDef *def; const CtVal *v; size_t n; uint32_t variant; } agg;  /* struct, enum */
    const HirTy *ty;
    struct { const Node *node; TokSlice toks; int cat /* ParseCat */; uint32_t hyg; Pos pos; } tok;
} as; };
/* ct.h */
typedef struct CtCtx CtCtx;
typedef struct Expansion { int pos_kind /* EX_ITEMS EX_STMTS EX_EXPR EX_TYPE EX_PAT EX_BLOCK */; const Node *call; HirDef *fn;
                           HirScope *scope; uint32_t seq; HirUnit *unit; HirExpr *out_expr; HirTy *out_ty; /* results */
                           HirStmts out_stmts; HirDefs out_items; } Expansion;
typedef struct CtIntrinsic { const char *unit, *name; int (*fn)(CtCtx *, const struct CtCall *, CtVal *out); } CtIntrinsic;
void ct_install(Sema *);
int  ct_eval_expr(CtCtx *, const HirExpr *, CtVal *out);               /* eval(e) */
int  ct_eval_bool(CtCtx *, const HirExpr *, Pos at, bool *out);        /* when: E602 */
int  ct_call_fn(CtCtx *, HirDef *fn, const struct CtArg *args, uint32_t n, Pos call, CtVal *out);
const CtIntrinsic *ct_intrinsic(const char *unit, const char *name); /* registry; E601-free lookup */
/* hyg.h */
typedef uint32_t HygId;               /* OriginId of the expansion whose quote wrote the node; 0 = source or call-site splice */
typedef struct HygEntry { OriginId org; HirDef *macro; HirScope *defscope; Pos root_pos; uint32_t serial; } HygEntry;
HygId hyg_new(Sema *, OriginId, HirDef *macro, HirScope *defscope, Pos root_pos);   /* called by expand_call.c with ast_origin_new */
const HygEntry *hyg_get(const Sema *, HygId);
HygId hyg_of(Sema *, const Node *);   /* chain org, parent, ...: first origin whose quote span contains the node's span; cached per NodeId; M5 compares these */
```

### `tcfg.h`, `prelude.h`, `cinclude.h`

```c
typedef struct TargetCfg { int arch, os, endian; uint32_t ptr_bits, usize_bits; bool hosted, debug, test_mode;
    int gc_binding, thread_binding, os_binding, math_binding; bool c_setjmp, c_stdio, c_stdlib, c_time, c_mem;
    uint32_t poll_interval_ms; bool has[32]; struct { uint32_t size, align; } prim[24]; /* layout model */ } TargetCfg;
void tcfg_host(TargetCfg *);  int tcfg_set(TargetCfg *, const char *key, const char *val);   /* M6 adds the file parser over tcfg_set */
void tcfg_text(const TargetCfg *, char *buf, size_t n);              /* canonical text, input of the hash */
/* prelude.h */
HirScope *prelude_scope(Sema *);  bool prelude_is_reserved(Sema *, Sym);  HirDef *prelude_prim(Sema *, Sym);
/* cinclude.h */
typedef struct CincRec { const char *name; bool quoted; const char *path; char sha[65]; } CincRec;
typedef struct CincResult { HirDefs defs; HirDefs skipped_prelude; Sym *untranslated; const char **untranslated_hdr; uint32_t nuntr;
                            char macro_hash[65]; const char *cc_id; } CincResult;
int cinclude_translate(Sema *, const char *real, const char *name, bool quoted, const SemaOpts *, CincResult *out, Pos at);
```

## Execution plan

Notation: task ids are `<stage letter><nn>`. Batch order inside a stage: `scaffold-0` (only `hir.h`, which every other header includes) → `scaffold` → `code-1` → `code-2` → `code-3` → `test` → `test-2` → `review`; a task depends only on tasks of earlier batches. `done when` is `make -C compiler` (library builds) or `make -C compiler test` (builds and runs all tests). All new `.c`/`.h` files are under `compiler/`; paths below omit that prefix. Tests under `tests/` are listed per file group. A task never edits another task's file in the same batch. Makefile changes happen only in task a01; all later `.c` and test files are picked up by wildcards (`src/sema/*.c`, `src/ct/*.c`, `src/driver/*.c`, `tools/*.c`, `tests/unit/test_*.c`, `tests/scripts/test_*.sh`).

### Stages and order

| Stage | Content | Tasks | Needs | Pool |
|---|---|---|---|---|
| M2a | Foundation: all headers, base additions, HIR constructors, tcfg, hygiene table, test driver | 34 | M0, `ast.h` of M1 | 4 |
| M2b | Resolver, scopes, prelude skeleton, modules (source level), first CLI | 34 | M2a, M1 parser | 6 |
| M2f | cinclude (C preprocessor, declaration parser, mapping, macros) | 24 | M2a | 4 |
| M2c | Interfaces: `.sci` write/read, staleness, build order, `compile` command | 26 | M2b | 4 |
| M2d | CT core: interpreter, fuel, `when`, `fn @` calls, consts, `std/target` | 34 | M2b | 6 |
| M2e | Quote, splice, hygiene, list splices, rest params, `std/meta`, embed, layout | 39 | M2d | 6 |
| M2g | Integration, ported m4 inventory, staleness for embed and cinclude, docs, Q-row index | 15 | M2c, M2e, M2f | 4 |

Parallel runs: after M2a, **M2b and M2f at the same time** (disjoint files: M2f owns `src/sema/c*.c`, `cmap_*`, `cmacro.c`, `tools/`, `tests/cinclude`, `tests/unit/test_c*.c`). After M2b, **M2c and M2d at the same time** (M2c owns `sexp.c`, `sci_*.c`, `stale.c`, `exports.c`, `build_order.c`, `cmd_compile.c`, edits `modules.c` and `resolve_unit.c`; M2d owns `src/ct/*` except the M2e files, `std/target.sc`, edits `cmd_check.c` and `hir_dump.c`). M2e needs M2d. M2g needs M2c, M2e and M2f.

Critical path: M2a (scaffold → code-1 → test) → M2b (code-1 → code-2 → test) → M2d (code-1 → code-2 → test) → M2e (code-1 → code-2 → test) → M2g. Longest chain in tasks: 5 stage-level hand-offs, each of three to four batches.

Totals after the reconcile: 200 tasks (M2a 28, M2b 34, M2f 24, M2c 26, M2d 34, M2e 39, M2g 15). Maximum parallel width: 16 (M2a scaffold), 16 (M2b code-1), 17 (M2d code-1 and M2e code-1). With the recommended pools of 4 to 6 per stage and two stages running together in two places (M2b with M2f, M2c with M2d), 10 workers are busy at the peak. Inherently sequential: the three-pass unit driver `resolve_unit.c` (b20) and the interplay of `expand_call.c`, `interp_call.c` and `quote.c`, which is why they sit in later batches.

### Stage M2a: foundation (28 tasks, pool 4)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE `mk/sema.mk` (`build/libsema.a` from `src/sema/*.c`, linked into `safec` and unit tests through M0's `ALL_TARGETS`/link-lib variables) and `mk/ct.mk` (`build/libct.a` from `src/ct/*.c`); `build/tools/*` from `tools/*.c`. No edit of `Makefile` (M0 rule: only M0 edits it; `safec` is already built from `src/driver/*.c` by M0) | — | `make -C compiler` |
| a02 | scaffold | CREATE `src/sema/ast_view.h` (read M1 `src/syntax/ast.h` and `ast_kinds.def` first; accessors, `hyg_of`) | M1 ast.h | `make -C compiler` |
| a03 | scaffold-0 | CREATE `src/sema/hir.h` (as in Interfaces) | — | `make -C compiler` |
| a04 | scaffold | CREATE `src/sema/sema.h` | a03 | `make -C compiler` |
| a05 | scaffold | CREATE `src/sema/diag_codes.h` (`#define SC_E116 116` … every code M2 emits, plus the note texts of E200/E606) | — | `make -C compiler` |
| a06 | scaffold | CREATE `src/sema/scope.h` | a03 | `make -C compiler` |
| a07 | scaffold | CREATE `src/sema/modules.h` | a03 | `make -C compiler` |
| a08 | scaffold | CREATE `src/sema/resolve.h` | a03 | `make -C compiler` |
| a09 | scaffold | CREATE `src/sema/interface.h` | a03 | `make -C compiler` |
| a10 | scaffold | CREATE `src/sema/cinclude.h` | a03 | `make -C compiler` |
| a11 | scaffold | CREATE `src/sema/prelude.h` | a03 | `make -C compiler` |
| a12 | scaffold | CREATE `src/sema/tcfg.h` | — | `make -C compiler` |
| a13 | scaffold | CREATE `src/ct/value.h` | a03 | `make -C compiler` |
| a14 | scaffold | CREATE `src/ct/ct.h` | a03 | `make -C compiler` |
| a15 | scaffold | CREATE `src/ct/hyg.h`, `src/driver/cmds.h` | a03 | `make -C compiler` |
| a18 | scaffold | CREATE `src/sema/fsutil.h` (`fs_read_all`, `fs_realpath`, `fs_join`, `fs_dirname`, `fs_is_regular`, `fs_size`, `fs_mtime`, `fs_mkdirs`, `fs_exists`), `src/sema/proc.h` (`proc_run(argv, env, stdin_text, out, err, status)` over `posix_spawn`) | — | `make -C compiler` |
| a19 | scaffold | CREATE the area directories with a `mode` file each (`tests/{resolve,modules,sci,ct,quote,meta,embed,cinclude}/mode` = `check`; `tests/scripts/mode` = `script`) and `tests/scripts/lib.sh` (temp dirs, `safec` path); EDIT `tests/lib/mode.sh` (M2's single designated mode task): add mode `check` (runs `safec --check`, honours `// expect:`, `// dump: hir|expanded|sci|consts` goldens, multi-file directories) and mode `script` (runs each `test_*.sh` with `lib.sh`, exit 0 = pass) | — | `make -C compiler` |
| a22 | code-1 | CREATE `src/sema/fsutil.c` | a18 | `make -C compiler` |
| a23 | code-1 | CREATE `src/sema/proc.c` | a18 | `make -C compiler` |
| a24 | code-1 | CREATE `src/sema/tcfg.c` (host preset from `uname`/compiler macros, key table, `tcfg_set`, canonical text, default layout model of linux-x86_64 and aarch64) | a12 | `make -C compiler` |
| a25 | code-1 | CREATE `src/sema/hir.c` (constructors, `hty_str`, `hty_head`) | a03 | `make -C compiler` |
| a26 | code-1 | CREATE `src/ct/hyg.c` (`HygEntry` table, `hyg_new/get`, `hyg_of` chain and span containment) | a15 | `make -C compiler` |
| a27 | code-1 | CREATE `src/sema/cc_info.c` (`cc_identity` from `--version`, `cc_macro_hash` from `-dM -E` of an empty source with the given flags; cached per process) | a10, a18 | `make -C compiler` |
| a32 | test | CREATE `tests/unit/test_fsutil.c` | a22 | `make -C compiler test` |
| a33 | test | CREATE `tests/unit/test_proc.c`, `tests/unit/test_cc_info.c` (needs `cc`) | a23, a27 | `make -C compiler test` |
| a34 | test | CREATE `tests/unit/test_tcfg.c`, `tests/unit/test_hyg.c` | a24, a26 | `make -C compiler test` |
| a35 | test | CREATE `tests/unit/test_hir.c` (every M2 header compiles together; constructors; `hty_str`) | a25 | `make -C compiler test` |
| a40 | review | review headers against spec cites and the assumptions list; no new files | all | `make -C compiler test` |

Parallel width: scaffold 19 (a01 to a19), code-1 8, test 6.

### Stage M2b: resolver, modules, first CLI (34 tasks, pool 6)

No scaffold (M2a owns the headers).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | code-1 | CREATE `src/sema/scope.c` (declare, lookup, no-shadowing, hygiene keys, `seq_limit`) | M2a | `make -C compiler` |
| b02 | code-1 | CREATE `src/sema/pragma.c` (table of §3.1, placement and target checks, E205 to E208, flags) | M2a | `make -C compiler` |
| b03 | code-1 | CREATE `src/sema/prelude.c` (primitive and constructor defs, reserved-name set, `prelude_load` loads the provided units `prelude/{core,reqs,builtins,ints,floats,cmp,index,laws,c99}.sc`, skipping files not yet written) | M2a | `make -C compiler` |
| b04 | code-1 | CREATE `prelude/core.sc` (declaration skeleton from §13.1 table, §4.3c `Option`/`Result` and variants, prelude requirement and task names of Q86/Q142/Q147/Q179, intrinsic `fn @error`, `eval`, `file`, `line`; no bodies, laws or satisfactions: M4 completes it) | M2a | `make -C compiler` |
| b05 | code-1 | CREATE `src/sema/modules.c` (find, canonical path, include-once, cycle chain, `unit_is_provided`; in-memory `Exports` shortcut) | M2a | `make -C compiler` |
| b06 | code-1 | CREATE `src/sema/hir_build_ty.c` | M2a | `make -C compiler` |
| b07 | code-1 | CREATE `src/sema/hir_build_expr.c` | M2a | `make -C compiler` |
| b08 | code-1 | CREATE `src/sema/hir_build_stmt.c` (blocks, locals with slot assignment, control flow, `HS_WHEN_CT` shell) | M2a | `make -C compiler` |
| b09 | code-1 | CREATE `src/sema/hir_build_pat.c` (ident patterns resolve to variant, const or binder) | M2a | `make -C compiler` |
| b10 | code-1 | CREATE `src/sema/hir_build_item.c` (struct, enum, union, alias, const, var, extern block, test, opaque requirement/satisfy/law) | M2a | `make -C compiler` |
| b11 | code-1 | CREATE `src/sema/hir_build_fn.c` (fn, `fn @`, methods, params, generics shell, rest parameters, diverges, intrinsic bodies; `ParseOpts.compiler_unit` set by the loader) | M2a | `make -C compiler` |
| b12 | code-1 | CREATE `src/sema/resolve_path.c` (a.b by kind, alias chains, E200/E203/E204) | M2a | `make -C compiler` |
| b13 | code-1 | CREATE `src/sema/hir_dump.c` (stable text dump, shows stamps `#hN`) | M2a | `make -C compiler` |
| b14 | code-1 | CREATE `src/sema/demand.c` (state machine, demand stack, E606 text) | M2a | `make -C compiler` |
| b15 | code-1 | CREATE `src/sema/sema.c` (context, unit table, `sema_diag` with both-position notes) | M2a | `make -C compiler` |
| b16 | code-1 | CREATE `src/ct/ct_install.c` (stub: leaves hooks NULL; M2d replaces), `src/driver/cmd_compile.c` (stub; M2c replaces) | M2a | `make -C compiler` |
| b20 | code-2 | CREATE `src/sema/resolve_unit.c` (passes 0, 1, 2, E201/E209/E210/E211-E213, source-order notes) | b01-b16 | `make -C compiler` |
| b21 | code-2 | EDIT M0c's `src/driver/options.c` (flag-table rows only: `--check`, `-I`, `--std-dir`, `--sci-dir`, `--prelude=FILE`, `--target`, `--cc`, `--cflag`, `-D`, `-U`, `--target-key=`, `--ptr-bits` and the other `tcfg_set` overrides, `--fuel`, `--embed-allow`, `--embed-max`, `--no-rebuild`, `--test-mode`, `--trace-io`, `--stats`, `--dump-hir|expanded|sci|consts`) and `src/driver/pipeline.c` (Stage rows `resolve`, `ct`, `check` after M1's `parse`). Does not create `main.c` and does not re-add M1's `--parse-only`/`--dump-ast`/`--dump-tokens` or M0's `--json`/`--version`; exit codes follow M0 (0/1/2) | b15 | `make -C compiler` |
| b22 | code-3 | CREATE `src/driver/cmd_check.c` (`safec check`: load main unit, process, print diagnostics, dumps) | b15, b20 | `make -C compiler` |
| b30 | test | CREATE `tests/unit/test_scope.c`, `tests/unit/test_pragma.c` | b01, b02 | `make -C compiler test` |
| b31 | test | CREATE `tests/unit/test_modules.c` (search order over a temp tree, cycle chain, include-once) | b05 | `make -C compiler test` |
| b32 | test | CREATE `tests/unit/test_prelude.c`, `tests/unit/test_demand.c` | b03, b14 | `make -C compiler test` |
| b33 | test | CREATE `tests/resolve/{ok_names,err_unresolved,err_declared_later}.sc` (+ goldens) | b22 | `make -C compiler test` |
| b34 | test | CREATE `tests/resolve/{err_dup_block,err_shadow_outer,err_shadow_qualifier,err_shadow_item}.sc` (Q128, E201) | b22 | `make -C compiler test` |
| b35 | test | CREATE `tests/resolve/{g_member_value,g_member_module,g_member_type,g_chain_path,err_member_private,err_member_missing}.sc` (a.b rules) | b22 | `make -C compiler test` |
| b36 | test | CREATE `tests/resolve/{g_alias_assoc,g_alias_chain,g_method_prelude_name}.sc` (Q175, Q181) | b22 | `make -C compiler test` |
| b37 | test | CREATE `tests/resolve/{err_prelude_item,err_prelude_foreign,err_prelude_local}.sc` (E209) | b22 | `make -C compiler test` |
| b38 | test | CREATE `tests/resolve/{err_intrinsic_outside,err_rest_param_misplaced,err_rt_ct_same_name}.sc` (E116, E117, E210) | b22 | `make -C compiler test` |
| b39 | test | CREATE `tests/resolve/{err_pragma_*}.sc` (E205 to E208), `tests/resolve/{err_test_dup,err_test_name,err_test_nested}.sc` (E211-E213) | b22 | `make -C compiler test` |
| b40 | test | CREATE `tests/modules/{g_search_quoted,g_search_bare,g_search_std_first,g_search_I_override,err_not_found}/` (multi-file cases with `cmd`) | b22 | `make -C compiler test` |
| b41 | test | CREATE `tests/modules/{ok_include_once,err_cycle,err_cycle_three,err_ambiguous_import,err_private_item}/` | b22 | `make -C compiler test` |
| b42 | test | CREATE `tests/modules/{ok_use_alias,ok_computed_path_literal,err_bare_std_quoted_style}/`, `tests/resolve/g_hir_all_forms.sc` (golden over every HIR kind) | b22 | `make -C compiler test` |
| b43 | test | CREATE `tests/resolve/g_prelude_names.sc` (every Q86 name reserved; `cinclude` skip case waits for M2g) | b22 | `make -C compiler test` |
| b50 | review | review against Requirements 1 to 9 | all | `make -C compiler test` |

Parallel width: code-1 16, code-2 3, test 14. `HS_WHEN_CT` and `HX_QUOTE` nodes are built but their evaluation waits for M2d, so M2b tests contain no `when` and no quote.

### Stage M2f: cinclude (24 tasks, pool 4, runs beside M2b)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| f00 | scaffold | CREATE `src/sema/cdecl.h` (C token, C type model `CType`, C declaration list, declarator results), `tools/cinctool.c` skeleton parsing `FILE.h [-I -D -U --cc --names=a,b]` | M2a | `make -C compiler` |
| f01 | code-1 | CREATE `src/sema/cc_run.c` (preprocess for declarations; macro dump; probe file for object-like macro expansions) | f00 | `make -C compiler` |
| f02 | code-1 | CREATE `src/sema/cdecl_lex.c` (C lexer, line markers, string/char/number tokens) | f00 | `make -C compiler` |
| f03 | code-1 | CREATE `src/sema/cdecl_parse_decl.c` (specifiers, declarators, abstract declarators, typedef, function prototypes) | f00 | `make -C compiler` |
| f04 | code-1 | CREATE `src/sema/cdecl_parse_agg.c` (struct, union, enum bodies, bit-fields, flexible arrays, anonymous members) | f00 | `make -C compiler` |
| f05 | code-1 | CREATE `src/sema/cdecl_parse_skip.c` (bodies, attributes, `__extension__`, asm labels, `_Static_assert`, error recovery) | f00 | `make -C compiler` |
| f06 | code-1 | CREATE `src/sema/cdecl_ice.c` (C99 6.6 integer constant expressions with usual conversions, casts, `sizeof`, char constants, enumerators) | f00 | `make -C compiler` |
| f07 | code-1 | CREATE `src/sema/cdecl_types.c` (C type size and alignment from `TargetCfg`, completeness, typedef resolution) | f00 | `make -C compiler` |
| f08 | code-1 | CREATE `src/sema/cmap_types.c` (§13.2/§13.3 mapping to `HirTy`: `c_*`, `usize`/`isize`, stdint typedefs, `ptr`/`ptr const`, `FILE`-like opaque types) | f00 | `make -C compiler` |
| f09 | code-1 | CREATE `src/sema/cmap_decls.c` (functions incl. variadic, `struct_X` names, transparent aggregates vs opaque, enum constants, typedef names) | f00 | `make -C compiler` |
| f10 | code-1 | CREATE `src/sema/cmacro.c` (Q67 translation, float folding text, untranslated list) | f00 | `make -C compiler` |
| f11 | code-1 | CREATE `src/sema/cinclude.c` (`cinclude_translate`, `CincRec`, macro-set hash, prelude-name skip list) | f00 | `make -C compiler` |
| f20 | code-2 | EDIT `tools/cinctool.c` (complete the tool over `cinclude_translate`) | f01-f11 | `make -C compiler` |
| f30 | test | CREATE `tests/unit/test_cdecl_lex.c` | f02 | `make -C compiler test` |
| f31 | test | CREATE `tests/unit/test_cdecl_parse.c` (declarators `int (*f(int))[3]`, arrays, function pointers, typedef chains) | f03, f04, f05 | `make -C compiler test` |
| f32 | test | CREATE `tests/unit/test_cdecl_ice.c`, `tests/unit/test_cmacro.c` | f06, f10 | `make -C compiler test` |
| f33 | test | CREATE `tests/unit/test_cmap.c` (type table of §13.3, LP64 and ILP32 configs) | f08, f09 | `make -C compiler test` |
| f34 | code-1 | CREATE `tests/cinclude/inc/{basic,tags,opaque,enums,macros,funcs,preproc}.h` (hand-written headers) | — (hand-written fixtures) | `make -C compiler` |
| f35 | test | CREATE `tests/scripts/test_cinclude_translate.sh` + goldens: typedef names, `struct_X` tags, transparent aggregates | f20, f34 | `make -C compiler test` |
| f36 | test | CREATE `tests/scripts/test_cinclude_opaque.sh` + goldens: incomplete, bit-field, flexible array, unmappable member | f20, f34 | `make -C compiler test` |
| f37 | test | CREATE `tests/scripts/test_cinclude_macros.sh` + goldens: integer ICE, char, enum-valued, string, float, skipped function-like and run-time macros, macro of macro | f20, f34 | `make -C compiler test` |
| f38 | test | CREATE `tests/scripts/test_cinclude_funcs.sh` + goldens: variadic, `const char *`, restrict dropped, function pointers, `-D`/`-U`/`-I` effects | f20, f34 | `make -C compiler test` |
| f39 | test | CREATE `tests/scripts/test_cinclude_system.sh` (selected names of `stdlib.h`, `stdio.h`, `stdint.h`, `limits.h`, `errno.h`, checked by name so libc differences do not matter) | f20 | `make -C compiler test` |
| f50 | review | review against Requirements 32, 33 and Q65/Q67/Q74 | all | `make -C compiler test` |

Parallel width: code-1 11, test 10. Integration with the resolver (unqualified skip of prelude names, `use c = cinclude`) is in M2g.

### Stage M2c: interfaces and staleness (26 tasks, pool 4, runs beside M2d)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c01 | code-1 | CREATE `src/sema/sexp.c` (reader and canonical writer, escapes, error positions) | M2b | `make -C compiler` |
| c02 | code-1 | CREATE `src/sema/sci_ty.c` (`HirTy` ⇄ sexp) | M2b | `make -C compiler` |
| c03 | code-1 | CREATE `src/sema/sci_write.c` (unit, config, imports, hidden, const, struct, enum, union, alias, fn, method, foreign) | M2b | `make -C compiler` |
| c04 | code-1 | CREATE `src/sema/sci_write_ct.c` (`ctfn` bodies with padded positions, ct closure, const values) | M2b | `make -C compiler` |
| c05 | code-1 | CREATE `src/sema/sci_read.c` (version check, unknown `x-` skip, typed views) | M2b | `make -C compiler` |
| c06 | code-1 | CREATE `src/sema/sci_hash.c` (source hash, interface hash, `cfg_hash`) | M2b | `make -C compiler` |
| c07 | code-1 | CREATE `src/sema/stale.c` (rules of Requirement 12, `StaleWhy`) | M2b | `make -C compiler` |
| c08 | code-1 | CREATE `src/sema/exports.c` (stubs from `Sci`, `DF_HIDDEN` names, definition-site scope of each `fn @`) | M2b | `make -C compiler` |
| c09 | code-1 | CREATE `src/sema/build_order.c` (`ensure_current`: read, stale test, rebuild dependencies first, E202, E404 with `--no-rebuild`) | M2b | `make -C compiler` |
| c10 | code-1 | CREATE `docs/interface-format.md` | M2b | `make -C compiler` |
| c20 | code-2 | EDIT `src/sema/modules.c` (remove `SEMA_SHORTCUT_IMPORTS`; import through `ensure_current` and `exports_from_sci`; `--trace-io` log) | c01-c09 | `make -C compiler` |
| c21 | code-2 | EDIT `src/sema/resolve_unit.c` (record `hidden`, E204 from hidden stubs, definition-site scope use) | c08 | `make -C compiler` |
| c22 | code-2 | EDIT `src/driver/cmd_compile.c` (`safec compile`: process, write `FILE.sci` under `--sci-dir` or beside the root) | c03 | `make -C compiler` |
| c30 | test | CREATE `tests/unit/test_sexp.c` | c01 | `make -C compiler test` |
| c31 | test | CREATE `tests/unit/test_sci_roundtrip.c` (every record kind, `write(read(write))` identical; malformed and unknown version) | c02-c05 | `make -C compiler test` |
| c32 | test | CREATE `tests/unit/test_stale.c` (each `StaleWhy` over temp files) | c07 | `make -C compiler test` |
| c33 | test | CREATE `tests/sci/g_iface_all_decls.sc` (+ golden of `--dump-sci`) and `tests/sci/err_malformed.sh` case | c22 | `make -C compiler test` |
| c34 | test | CREATE `tests/modules/two_unit/` (main imports geom with `include` and `use`, uses a `pub const` and a type) | c22 | `make -C compiler test` |
| c35 | test | CREATE `tests/modules/{err_two_unit_private,err_two_unit_missing,err_two_unit_cycle}/` (E204 through interface, E200, E202) | c22 | `make -C compiler test` |
| c36 | test | CREATE `tests/scripts/test_stale_basic.sh` (source change, touch only, deleted interface, version bump) | c22 | `make -C compiler test` |
| c37 | test | CREATE `tests/scripts/test_stale_propagation.sh` (a imports b imports c; change c; order of rebuild) | c22 | `make -C compiler test` |
| c38 | test | CREATE `tests/scripts/test_stale_config.sh` (`--ptr-bits`, `--release`, `--cc` identity, `--test-mode` change the hash) | c22 | `make -C compiler test` |
| c39 | test | CREATE `tests/scripts/test_stale_search.sh` (`-I` change moves an include to another file; std override) | c22 | `make -C compiler test` |
| c40 | test | CREATE `tests/scripts/test_determinism.sh` (two runs, and a relocated copy of the tree, `cmp` of every `.sci`) | c22 | `make -C compiler test` |
| c41 | test | CREATE `tests/scripts/test_no_rebuild.sh` (E404 under `--no-rebuild`, never uses a stale interface), `tests/scripts/test_reads_only_interfaces.sh` (`--trace-io`: an import's `.sc` is opened only for hashing or compiling) | c22 | `make -C compiler test` |
| c50 | review | review against Requirements 10 to 13 | all | `make -C compiler test` |

Parallel width: code-1 10, code-2 3, test 12. Embed and cinclude records are written empty here and filled in M2g.

### Stage M2d: CT core (34 tasks, pool 6, runs beside M2c)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | code-1 | CREATE `src/ct/value.c` (alloc, copy, equality, print for dumps) | M2b | `make -C compiler` |
| d02 | code-1 | CREATE `src/ct/arith.c` (wrapping ops by width, shifts, `as`, traps, `c_*`/`usize` widths from `tcfg`) | M2b | `make -C compiler` |
| d03 | code-1 | CREATE `src/ct/fuel.c` (budget per root evaluation, steps, E600 text, depth limit) | M2b | `make -C compiler` |
| d04 | code-1 | CREATE `src/ct/calltrace.c` (frames to notes, outermost call site) | M2b | `make -C compiler` |
| d05 | code-1 | CREATE `src/ct/interp_expr.c` (literals, names by slot or def, unary/binary, casts, index, field, array/struct/tuple literals, `if`/`match` as values, E603) | M2b | `make -C compiler` |
| d06 | code-1 | CREATE `src/ct/interp_stmt.c` (blocks, `const`/`var`, assignment, `if`, `while`, `for` over ranges and arrays, `break`/`continue`/`return`, loops tail value, lazy `HS_WHEN_CT`) | M2b | `make -C compiler` |
| d07 | code-1 | CREATE `src/ct/interp_pat.c` (literal, binder, variant, tuple, or, range patterns) | M2b | `make -C compiler` |
| d08 | code-1 | CREATE `src/ct/interp_call.c` (`fn @` calls, argument binding by parameter kind, recursion, intrinsic dispatch) | M2b | `make -C compiler` |
| d09 | code-1 | CREATE `src/ct/intrinsic.c` (registry by unit and name, "unimplemented intrinsic" check when a provided unit is built) | M2b | `make -C compiler` |
| d10 | code-1 | CREATE `src/ct/ct_consts.c` (`eval_const` lazy and cached, E606, `eval_len`) | M2b | `make -C compiler` |
| d11 | code-1 | CREATE `src/ct/ct_target.c` (`std/target` intrinsic constants from `TargetCfg`) | M2b | `make -C compiler` |
| d12 | code-1 | CREATE `src/ct/ct_builtin.c` (`error`, `eval`, `file`, `line`) | M2b | `make -C compiler` |
| d13 | code-1 | CREATE `src/ct/expand_when.c` (item, statement, expression `when`; token branches parsed on demand; E602; no new scope) | M2b | `make -C compiler` |
| d14 | code-1 | CREATE `src/ct/expand_call.c` (every position; result kinds, E605, value results to `HX_CTVAL`; syntax results from pass-through tokens; errors yield `HX_ERR`) | M2b | `make -C compiler` |
| d15 | code-1 | EDIT `src/ct/ct_install.c` (fill hooks, create `CtCtx`) | M2b | `make -C compiler` |
| d16 | code-1 | CREATE `std/target.sc` (every constant of target.md §3 as intrinsic constants) | M2b | `make -C compiler` |
| d17 | code-1 | CREATE `src/ct/ct_ctonly.c` (compile-time-only type predicate, E608 at run-time uses, E603 scan) | M2b | `make -C compiler` |
| d20 | code-2 | EDIT `src/driver/cmd_check.c` (`--stats`, `--dump-consts`, `--dump-expanded`) | d01-d17 | `make -C compiler` |
| d21 | code-2 | EDIT `src/sema/hir_dump.c` (print `HX_CTVAL`, expanded forms) | d01 | `make -C compiler` |
| d30 | test | CREATE `tests/unit/test_arith.c`, `tests/unit/test_value.c`, `tests/unit/test_fuel.c` | d01-d03 | `make -C compiler test` |
| d31 | test | CREATE `tests/ct/{ok_ct_loops,ok_expr_macro,ok_ct_recursion}.sc` (port of `ok_ct_loops.sc`, `ok_macro.sc`) | d20 | `make -C compiler test` |
| d32 | test | CREATE `tests/ct/{err_fuel,err_depth}.sc` (port of `err_fuel.sc`, E600 names `@spin`, finishes under 1 s) | d20 | `make -C compiler test` |
| d33 | test | CREATE `tests/ct/{err_error,err_error_in_body}.sc` (port of `err_error.sc` and `err_error_runtime.sc`: E601 with `in @check_size`, `in @checked`, `from main`) | d20 | `make -C compiler test` |
| d34 | test | CREATE `tests/ct/{g_when_const,g_when_item,g_when_expr}.sc` (port of `when_const.sc`: untaken branch with a name error and unbalanced-free tokens is not resolved) | d20 | `make -C compiler test` |
| d35 | test | CREATE `tests/ct/{err_when_selected,err_when_not_bool,err_when_expr_no_else}.sc` (port of `err_when_selected.sc` as E200 in the taken branch; E602) | d20 | `make -C compiler test` |
| d36 | test | CREATE `tests/ct/{g_stats_loop,g_const_lazy,g_array_len_ct}.sc` (port of `stats_loop.sc`: `--stats` reports steps over 1000, `--dump-consts` shows 499500) | d20 | `make -C compiler test` |
| d37 | test | CREATE `tests/ct/{err_cycle_const,err_cycle_fn,err_declared_later}.sc` (E606 names all items; Q118 order) | d20 | `make -C compiler test` |
| d38 | test | CREATE `tests/ct/{err_float,err_ctonly_runtime,err_ctonly_field}.sc` (E603, E608) | d20 | `make -C compiler test` |
| d39 | test | CREATE `tests/ct/{g_target_when,g_target_override}.sc` (`std/target` branches, `--ptr-bits` changes the taken branch) | d20, d16 | `make -C compiler test` |
| d40 | test | CREATE `tests/ct/{err_intrinsic_missing,ok_intrinsic_bound}.sc` (a provided unit with an unimplemented intrinsic) | d20 | `make -C compiler test` |
| d41 | test | CREATE `tests/ct/{err_unrun_ctfn_name,g_ctfn_body_checked}.sc` (prototype gap 10) | d20 | `make -C compiler test` |
| d42 | test | CREATE `tests/ct/{g_int_wrap,err_div_zero,err_min_div_neg1,err_shift_range,err_cast_range,err_index_oob}.sc` | d20 | `make -C compiler test` |
| d43 | test | CREATE `tests/ct/{g_untaken_when_in_ctfn,g_taken_when_in_ctfn_lazy}.sc` (meta.md §5.8 `leaves` pattern with interpreter-dependent `when`; `seq_limit`) | d20 | `make -C compiler test` |
| d50 | review | review against Requirements 14 to 20 | all | `make -C compiler test` |

Parallel width: code-1 17, code-2 2, test 14.

### Stage M2e: quote, hygiene, meta, embed, layout (39 tasks, pool 6)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e01 | code-1 | CREATE `src/ct/token.c` (token values, categories, kind, children, text rendering) | M2d | `make -C compiler` |
| e02 | code-1 | CREATE `src/ct/quote.c` (parse in expected category, template cache, E605) | M2d | `make -C compiler` |
| e03 | code-1 | CREATE `src/ct/splice.c` (instantiate templates, `$x` forms, E604) | M2d | `make -C compiler` |
| e04 | code-1 | CREATE `src/ct/seqsplice.c` (list splices, empty-splice rules, element index in E605) | M2d | `make -C compiler` |
| e05 | code-1 | CREATE `src/ct/hyg_stamp.c` (`hyg_new` on expansion, binder keys, hygienic item names, definition-site scope, `meta.ident` virtual-file identifiers) | M2d | `make -C compiler` |
| e06 | code-1 | CREATE `src/ct/multi_item.c` (item-level expansion list, Q152 binding rule) | M2d | `make -C compiler` |
| e07 | code-1 | CREATE `src/ct/rest_param.c` (bind `...C`, parse each argument in `C`, E605) | M2d | `make -C compiler` |
| e08 | code-1 | CREATE `src/ct/meta_types.c` (`kind_of`, `type_name`, `fields_of`, `variants_of`, `params_of`, `uses_param`; codes E607/E308/E200/E606) | M2d | `make -C compiler` |
| e09 | code-1 | CREATE `src/ct/layout.c` (size, alignment, offsets, E609, layout-check records, Q63 pragmas) and `offset_of` | M2d | `make -C compiler` |
| e10 | code-1 | CREATE `src/ct/meta_str.c` (`concat`, `to_text`, `to_hex`, `bytes`, `from_bytes`, `ident`; fuel per 64 bytes) | M2d | `make -C compiler` |
| e11 | code-1 | CREATE `src/ct/meta_tok.c` (`token_kind`, `children`, `ident_text`, `literal_text`) | M2d | `make -C compiler` |
| e12 | code-1 | CREATE `src/ct/meta_pos.c` (`column`, `text_of`, call-site position rule for `file`/`line`) | M2d | `make -C compiler` |
| e13 | code-1 | CREATE `src/ct/meta_assert.c` (`static_assert`) | M2d | `make -C compiler` |
| e14 | code-1 | CREATE `src/ct/embed.c` (`embed`, `embed_str`, `EmbedRec`) | M2d | `make -C compiler` |
| e15 | code-1 | CREATE `src/ct/sandbox.c` (roots, `realpath`, regular file, size limit, E610 to E613) | M2d | `make -C compiler` |
| e16 | code-1 | CREATE `src/ct/ct_materialise.c` (`HX_CTBYTES`) | M2d | `make -C compiler` |
| e17 | code-1 | CREATE `std/meta.sc` (types and intrinsic declarations of meta.md §3, §5) | M2d | `make -C compiler` |
| e20 | code-2 | EDIT `src/ct/expand_call.c` (quote results, multi-item, rest parameters, categories, value results through `ct_materialise`) | e01-e17 | `make -C compiler` |
| e21 | code-2 | EDIT `src/ct/intrinsic.c` (register the tables of e08 to e14) | e08-e14 | `make -C compiler` |
| e22 | code-2 | EDIT `src/ct/interp_call.c` (token arguments, `T: type` arguments, rest binding) | e01, e07 | `make -C compiler` |
| e23 | code-2 | EDIT `src/driver/cmd_check.c` (`--dump-layout-checks`, embed flags into `SemaOpts`) | e09, e14 | `make -C compiler` |
| e30 | test | CREATE `tests/unit/test_token.c` (kinds and children over parsed fragments, text rendering, whitespace rule) | e01 | `make -C compiler test` |
| e31 | test | CREATE `tests/quote/{g_foreach,g_foreach_hand,g_print,g_print_types}.sc` (ports of `foreach.sc`, `foreach_hand.sc`, `ok_print.sc`, `ok_print_types.sc` in `spec/examples/print*.sc` syntax; `// run:` kept) | e20-e22 | `make -C compiler test` |
| e32 | test | CREATE `tests/quote/{err_quote_cat,err_splice_cat,err_splice_unbound,err_splice_outside_quote}.sc` (E605, E604; ports of `err_quote_cat.sc`, `err_splice.sc`) | e20-e22 | `make -C compiler test` |
| e33 | test | CREATE `tests/quote/{g_provenance_type_err,g_provenance_nested}.sc` (port of `err_splice_type.sc` as E200 in spliced code; notes name quote and call site; macro calling macro, AC-18.4) | e20-e22 | `make -C compiler test` |
| e34 | test | CREATE `tests/quote/{g_hyg_no_capture,g_hyg_caller_no_capture,g_hyg_block_param,g_hyg_spliced_binders}.sc` | e20-e22 | `make -C compiler test` |
| e35 | test | CREATE `tests/quote/{two_unit_macro,err_macro_private_free_name,g_macro_defsite_alias}/` (imported `fn @`, definition-site resolution, E204) | e20-e22 | `make -C compiler test` |
| e36 | test | CREATE `tests/quote/{g_multi_item,g_multi_item_hygiene,err_literal_name_not_nameable}.sc` (Q152) | e20-e22 | `make -C compiler test` |
| e37 | test | CREATE `tests/quote/{g_list_splice_args,g_list_splice_items,g_list_splice_match_arms,g_empty_splice_groups,err_splice_element_category}.sc` | e20-e22 | `make -C compiler test` |
| e38 | test | CREATE `tests/quote/{g_rest_param,err_rest_not_last,err_rest_in_runtime_fn,err_rest_arg_category}.sc` (Q167, E117, E605) | e20-e22 | `make -C compiler test` |
| e39 | test | CREATE `tests/meta/{g_fields_of,g_variants_of,g_params_of,g_kind_type_name,err_fields_of_nonstruct,err_declared_later,g_visibility_unit}.sc` | e20-e22 | `make -C compiler test` |
| e40 | test | CREATE `tests/meta/{g_strings,g_const_str_materialised,err_ident_invalid,err_ident_reserved,err_concat_nonstr,err_float_in_meta,g_str_fuel_cost}.sc` | e20-e22 | `make -C compiler test` |
| e41 | test | CREATE `tests/meta/{g_leaves,g_children_kinds,err_ident_text_wrong,g_literal_text_float}.sc` (meta.md §5.8 example and the float pass-through) | e20-e22 | `make -C compiler test` |
| e42 | test | CREATE `tests/meta/{ok_static_assert,err_static_assert,err_static_assert_nonbool,g_error_in_quote}.sc` (E601, E511) | e20-e22 | `make -C compiler test` |
| e43 | test | CREATE `tests/embed/{g_embed,g_embed_str,err_embed_missing,err_embed_escape,err_embed_dir,err_embed_symlink_out,ok_embed_allow,err_embed_max}/` (E610 to E613) | e20-e23 | `make -C compiler test` |
| e44 | test | CREATE `tests/meta/{g_sizeof_ct,g_alignof_ct,g_offset_of,g_layout_packed,err_sizeof_abstract}.sc` (+ `--dump-layout-checks` golden, E609) | e20-e23 | `make -C compiler test` |
| e45 | test | CREATE `tests/quote/{g_callsite_positions,g_callsite_nested,g_stamps_dump}.sc` (Q153, Q58 data in the dump) | e20-e22 | `make -C compiler test` |
| e46 | test | CREATE `tests/quote/{ok_derive_eq_ident,ok_item_macro_in_import}/` (the `derive_eq` example of meta.md §5.7, spliced `meta.ident` name binds in the caller) | e20-e22 | `make -C compiler test` |
| e50 | review | review against Requirements 21 to 31 | all | `make -C compiler test` |

Parallel width: code-1 17, code-2 4, test 17. `e20` to `e23` are the only tasks in code-2 and they edit four different files; `expand_call.c`, `interp_call.c` and `quote.c` interact, so the review task `e50` runs the whole `tests/quote` and `tests/meta` sets twice (normal and `GOLDEN_UPDATE` diff clean).

### Stage M2g: integration and close (15 tasks, pool 4)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| g01 | code-1 | EDIT `src/sema/resolve_unit.c` (call `cinclude_translate`, unqualified skip of prelude names, `use c = cinclude`, `HirUnit.cincs`, untranslated-macro error at use) | M2c, M2e, M2f | `make -C compiler` |
| g02 | code-1 | EDIT `src/sema/sci_write.c` (embed records, cinclude records, macro hash, layout checks, test-mode flag) | M2c, M2e, M2f | `make -C compiler` |
| g03 | code-1 | EDIT `src/sema/stale.c` (embed re-resolution, include re-resolution, header hash) | M2c, M2e, M2f | `make -C compiler` |
| g04 | code-1 | EDIT `src/sema/modules.c` (cinclude search forms, `file()` root) | M2c, M2e, M2f | `make -C compiler` |
| g05 | code-1 | EDIT `src/driver/cmd_check.c`, EDIT `src/driver/cmd_compile.c` (`--dump-cinclude`, report lines for embeds and headers) | M2c, M2e, M2f | `make -C compiler` |
| g06 | code-1 | EDIT `tests/qrows.txt` (rows of Requirement 35; create if M0 has not) | M2c, M2e, M2f | `make -C compiler` |
| g07 | code-1 | CREATE `docs/ct-resolve.md` (architecture of M2 for later maintainers: passes, hygiene, demand, hooks), EDIT `docs/spec-issues.md` (Open questions below) | M2c, M2e, M2f | `make -C compiler` |
| g30 | test | CREATE `tests/modules/{g_include_computed_path,g_include_I,err_include_cycle_chain}/` (port of E2g: relative and computed paths, `-I`, cycle text) | g04, g05 | `make -C compiler test` |
| g31 | test | CREATE `tests/cinclude/{g_cinclude_unqualified_skips_free,g_use_c_cinclude,err_untranslated_macro_use,g_macro_const_in_when}/` | g01, g05 | `make -C compiler test` |
| g32 | test | CREATE `tests/scripts/test_stale_embed.sh` (embed content change, file removed, root change via `-I`, cross-unit embed record) | g02, g03 | `make -C compiler test` |
| g33 | test | CREATE `tests/scripts/test_stale_cinclude.sh` (`--cc` wrapper script printing another version or another macro set; header edit) | g02, g03 | `make -C compiler test` |
| g34 | test | CREATE `tests/modules/accept_two_unit_all/` (acceptance: a unit with an imported macro using `embed`, `cinclude`, `std/target`, `static_assert`; second unit imports it; rebuild after changing the embedded file) | g01-g05 | `make -C compiler test` |
| g35 | test-2 | CREATE `tests/scripts/test_m4_inventory.sh` (every file of `experiments/prototype/tests/m4/` is either ported (named in `tests/ct/PORTED.txt`) or deferred with the milestone that enforces it) and `tests/ct/PORTED.txt` | g30, d31-d43, e31-e33 | `make -C compiler test` |
| g36 | test | CREATE `tests/scripts/test_exit_codes.sh` (0, 1, 2 per D.2), `tests/scripts/test_codes_covered.sh` (each code of Requirement 35 appears in an `err_*` expectation) | g05 | `make -C compiler test` |
| g50 | review | review of all Requirements, full `make -C compiler test` under ASan/UBSan, compare list of Annex A rows with `tests/qrows.txt` | all | `make -C compiler test` |

Parallel width: code-1 7, test 7. Not enough work for more than 4 workers; the stage is short.

## Open questions

These go to `compiler/docs/spec-issues.md` (task g07). The reading implemented is stated.

1. **Forward references among top-level items.** `spec/language.md` §6.2 says a name is visible from its declaration to the end of its block, §9.7 allows mutually recursive run-time functions, and §3.2 says compile-time calls run in source order. Implemented: bodies and initializers see the whole unit; compile-time code sees items declared so far; the E200 note says why (Design, "Visibility rule").
2. **Constant values in the interface.** §2.1 lists signatures and `fn @` bodies but not the value of a `pub const`, which an importer needs for array lengths and `when`. Implemented: the value is recorded when compile-time evaluable.
3. **Private helpers of a `pub fn @`.** An importer must run the body, so it needs the `fn @`s and constants the body reaches, public or not. Implemented: the whole transitive closure is in the interface and stays invisible to importers by name.
4. **Free names in an imported quote.** "Resolves at the definition site" (§3.5) is silent on privacy. Implemented: only `pub` items of the defining unit, plus its import aliases, are reachable (E204 otherwise), because a private run-time item lowers to a C `static`.
5. **Locals that equal a prelude name, or an own item that equals an unqualified imported name.** Q128 (one namespace, no shadowing) and E209 (items only) both apply. Implemented: both are E201.
6. **Codes for: a method named like a field (§6.7); a method on a builtin constructor outside the prelude; an unimplemented intrinsic; a missing `include` file.** No code is assigned. Implemented: E201, E209, a codeless error, and E200.
7. **Fuel.** The default budget, its scope (per outermost evaluation) and the 256-frame limit are not in the spec. They affect which programs compile; whether they belong in the configuration hash is open. Implemented: 1,000,000 steps, 256 frames, not hashed.
8. **cinclude flags.** Q67 says the preprocessor sees the C compiler's flags but not which `-std=` or feature macros the C output is built with. Implemented: exactly the flags given by `--cc`/`--cflag`/`-D`/`-U`/`-I`, recorded in the macro hash.
9. **cinclude staleness.** §5 lists the compiler identity and macro hash but not the header contents. Implemented: the header file's SHA-256 is recorded and checked; headers it includes are not.
10. **cinclude details.** The error code of "naming an untranslated macro" (Q67), `noreturn` functions (map to `diverges`?), `static inline` functions, `long double`, and `_Bool` mapping are not specified. Implemented: no code (codeless error naming macro, header and wrapper), functions with `noreturn` are plain functions, `static inline` bodies are skipped and the function is declared, `long double` makes the declaration opaque and unusable, `_Bool` is `bool`.
11. **Names of private items in the interface.** Needed only to tell E204 from E200 across units; an implementation detail of the format.
12. **`test` items.** Compiled only in test mode and never in an interface (§5). Implemented: M2 records them in the HirUnit and drops them from `.sci`; `--test-mode` is part of the configuration hash.
13. **A module qualifier used as a value** (`io` alone). Implemented: E200 "module `io` is not a value".
14. **Layout of tagged enums, closures and trait objects in compile-time `sizeof`.** Depends on the C lowering of M6. Implemented: E609-style error "layout unavailable" until M6 supplies the model.
15. **`when` inside `fn @` bodies.** §3.4 says the untaken branch is not parsed, §5.8 of meta.md uses `when` on an interpreter local. Implemented: evaluated when reached, taken branch parsed and resolved then, cached per `(when, side)`.
16. **Visibility judged by which unit.** `fields_of` returns private fields "in the unit that declares `T`". For a macro defined in unit A and expanded in unit B, implemented: unit B (the unit whose output holds the expansion).
17. **Prelude ownership.** Resolved by the reconcile: M2 writes the declaration skeleton `prelude/core.sc` and `std/meta.sc`, `std/target.sc`; M4 EDITs `core.sc` and writes the other prelude units, which `prelude_load` already lists.
18. **Derived contracts in the interface.** §2.1 says contracts are part of signatures; propositions are M7. Implemented: written as opaque source text under `(contracts …)` when present.
19. **`file()` root for imported macros.** "Relative to its search root" is taken to mean the root of the file holding the outermost run-time call.
20. **Interface location.** `FILE.sci` is conventional (§5) but a read-only toolchain `std` directory cannot hold them. Implemented: `--sci-dir`, default beside the source root.
21. **Diagnostic notes.** Resolved by the reconcile: M0b's `diag_note` attaches each note to its error's `DiagId`, so sorting never detaches it.
