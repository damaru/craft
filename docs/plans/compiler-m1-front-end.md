# PRD: `compiler/src/syntax`, the front end of `safec` (M1)

Status: draft
Workspace: existing (`compiler/` has `src/base/` and `tests/unit/` from M0 at commit 96188d7; `src/syntax/` and `tests/grammar/` do not exist yet)
Parent: docs/plans/safec-compiler.md (milestone M1; requirements 5, 6, 7)
Depends on: docs/plans/compiler-m0-scaffold.md: M0a (Makefile with the build layout contract, `tests/run.sh`, `tests/lib/mode.sh`, qcheck), M0b (`vec.h`, `strbuf.h`, `diag_note`, `base/codes.h`), M0c (driver tables `options.h`/`options.c`/`pipeline.c`/`cmds.c`, `safec`); the base slice of docs/plans/compiler-base.md
Related: spec/grammar.md (all), spec/language.md §1, §5, §15.2 (E100–E117), Annex A rows Q101, Q103–Q113, Q120, Q121, Q126, Q134, Q141, Q146, Q147, Q149, Q151, Q152, Q153, Q156, Q157, Q164, Q167; experiments/prototype/docs/grammar-conformance-plan.md

## Problem

`spec/grammar.md` is normative (Q114), and the new compiler needs a front end that accepts exactly it. The prototype has one (`experiments/prototype/src/lexer.c` 393 lines, `parser.c` 3,088, `ast.c` 290, `ast.h` 220, tests in `tests/grammar/`), but it cannot be carried over unchanged:

- **Gaps against the grammar.** Running `--parse-only` over the 44 files of `spec/examples/` and `book/examples/` today parses 38; the 6 failures are real gaps: `[..]` zero-fill array literals (`ch-08/generic_stack.sc:7`), multi-line array literals ending in `]` (`ch-08/trait_objects.sc:32`, `ch-03/labelled_loop.sc:21`), `sizeof(T)` (`ch-09/std_meta.sc:11`: `sizeof` is reserved but never parsed), and expression type arguments (`ch-10.1/06_lemmas_and_prelude.sc:9`: `eq(u32, dbl(n) + 0, n + n)`, `05_absurd_and_hypotheses.sc:10`: `xs[0]` as a type argument). Also missing: `alignof` (not in the prototype's `RESERVED` table, `lexer.c:15`), raw strings (Q141, no `r"` in `lexer.c`), the `exists`/`forall` quantifier (Q151), `diverges` (Q149, no match in `parser.c`), rest parameters `name: ...C` (Q167; `parser.c:2401` knows only the foreign `...`), and the new codes E110, E115, E116, E117 (no test for them in `tests/grammar`).
- **A back-end shaped AST.** The prototype AST (`ast.h`) carries `Node.ty` for the type checker, `X_UNSUPPORTED` + `ast_gate` (E499, 104 `unsup_*` tests) to hide constructs the prototype back end cannot model, prototype-only forms (`law name over T { e }`, `(name) => { }` block literals, the untyped `[a, b]` list, `E_QUOTE` as a parsed statement list), and line numbers instead of byte offsets. The tree is mutable (`check.c` writes types into it), has no node ids, and records a splice origin only as `{file, line}` pairs (`Org`).
- **Eager parsing of token trees.** Q110 and §3.4 say a `quote` body and an untaken `when` branch are balanced token trees parsed later, in a category the context fixes. The prototype parses quote bodies as statements at once and parses both `when` branches.
- **One error per run, with line only.** Diagnostics use a 256-byte message and a line number; the spec wants code, span and 1-based UTF-8 byte columns (Q153, §15.1), and diagnostics for spliced code must name both the quote and the call site (AC-18.4).

Every later milestone (M2 resolver and compile-time interpreter, M3 typer, ...) reads this tree. Its shape therefore has to be fixed now, in writing, so those milestones can be planned against it.

## Goal

`compiler/src/syntax/` holds a lexer, a parser and an immutable, id-numbered, span-carrying AST that accepts exactly `spec/grammar.md`, rejects the rest with E100–E117, and can be dumped as a deterministic text form (`--dump-ast`) for golden tests. A test tool `build/scparse` exercises the library directly; the `safec` driver created by M0c gains `--parse-only`, `--dump-ast` and `--dump-tokens`, so the conformance tests run through M0's runner. The prototype grammar suite (about 207 files) and a new suite pass, and all 44 files of `spec/examples/` and `book/examples/` parse.

## Non-goals

- No name resolution, no types, no expansion of `include`, `fn @` calls, `when` or `quote` (M2). The parser only produces the tree, token trees for `when`/`quote`, and the `parse_tokens` entry that M2 uses to parse a quote's tokens in a category.
- No error-tolerant parsing for an IDE. Syntax-error recovery exists to report every syntax error of a file (Requirement 30), not to build a usable tree from broken input: a file with any error yields no tree.
- No new driver machinery: M0c owns `driver/main.c`, the option table and the stage table; M1 adds rows only (task A06) and one stage file. `scparse` stays as a test tool for category parsing (`--cat`).
- No semantic checks, even when they look syntactic: placement of pragmas (E205), `goto` outside `unsafe`, `const` outside a pointee (E315), integer-literal range (Q83), `exists`/`forall` outside a proposition, struct-literal field existence. The tree records what was written; later milestones judge it.
- No change to `spec/`. Where the grammar is silent or contradictory, the plan states the reading implemented and lists the point under Open questions (they go to `compiler/docs/spec-issues.md`).
- No pretty-printer (source regeneration from the AST) and no incremental parsing.

## Requirements

Lexer (spec/grammar.md §1, language.md §1, §5):

1. The lexer produces the tokens of grammar §1 with longest match, over UTF-8 source, skipping a leading BOM, accepting LF and CRLF. The BOM is not part of the text registered in the `SrcMap` (`parse_file` and the `parse` stage pass the text after it), so it does not count in line-1 columns (decided, R1-D6; recorded in spec-issues). A byte outside the source alphabet outside a comment, string or character literal (including any non-ASCII byte) is E100; invalid UTF-8 anywhere, including inside a comment, string or raw string (§1.1, Q141), is also E100 (the spec names no code: Open question 10). Offsets are byte offsets into the file text; line and column come from `srcmap_linecol` (Q153, M0 requirement 7).
2. The reserved words are exactly the 39 of language.md §1.4 (the list and its meaning table agree; decided R1-D1): `alignof as asm break const continue default defer else enum extern false fn for goto if in match null or pub quote return scope sizeof spawn start static struct switch test true type union unsafe use var when while`. They are keyword tokens, never identifiers. A reserved word where a name is required is E113 naming the word; `switch` anywhere an expression or statement may start is E109 naming `match`. A unit test asserts `KW_COUNT - 1 == 39` against this list, so a spec change is noticed. The contextual words of §1.4 stay identifier tokens (Requirement 17).
3. Numbers: decimal, `0x`, `0o`, `0b` with `_` separators; `010` is decimal ten; floats `1.5`, `1e9`, `2.5e-3`; a number right after a `.` token is a tuple index and takes no fraction, exponent or suffix (`t.0.1`, `0..n`, `1..2` split as in the prototype's G2 notes). An identifier character directly after a numeric literal, other than the exponent of a float and a duration suffix on a decimal integer, is E101 (`10u8`, `5sec`, `0x10s`, `1.5s`, `1_s`).
4. Duration literals (Q112): decimal integer, last char a digit, directly followed by `ms`, `s`, `m` or `h`, one token whose value is `u64` milliseconds; a value that overflows `u64` after scaling is E102.
5. Strings and characters: escapes `\n \t \r \0 \\ \" \' \xHH`, and `\u{HEX}` in character literals only; anything else, a bad `\x`, a non-scalar `\u{}`, an unterminated string, character literal or block comment, or a character literal that is not one scalar value is E100. The token value holds the decoded bytes (NUL allowed).
6. Raw strings (Q141): `r"..."` and `r#"..."#` with any `n >= 1`: verbatim body, line ends normalised to `\n`, ended by the first `"` followed by `n` `#`; a raw string starts where `r` is immediately followed by `"` or `#`, otherwise `r` begins an identifier; one not closed before end of file is E115. The body may span lines and contain NUL.
7. `$name` (no space) is one splice token; a `$` not followed by an identifier start is E103 at lex time (decided R1-D6, although §15.2 words E103 as "outside a quote"; recorded in spec-issues); a splice token met by the parser when `ParseOpts.splices` is false is E103. `@` is a token only directly after `fn`, otherwise E112. A `#` outside a literal or comment is E110, and the message names the Craft form (`include(...)`, `const`/`fn @`, `when`).
8. All lexical errors of a file are reported (each with code, byte span start and message); when a file has at least one, the parser does not run on it.

Parser (grammar §2, §3):

9. The parser accepts every production of grammar §2.1–§2.10 and produces the tree of the Interfaces section. Every production has at least one `ok_` test, named in the test's header comment.
10. The new constructs are in: array literals `[e1, ..., eK]`, `[]`, `[..]` and a trailing `..` (Q164, §2.8, note 5); raw strings (Req 6); `sizeof(T)` and `alignof(T)` with a type argument only (Q146); `exists(x: T, P)` and `forall(x: T, P)` quantifiers, which nest, with `exists`/`forall` ordinary identifiers elsewhere (Q151, Q112); rest parameters `name: ...C` as the last parameter of a `fn @` (Q167); `where` on `struct`, `enum` and `union` (Q156); `diverges` in the result position (Q149); expression type arguments `Name(T, expr, ...)` (§2.5 `type_arg`, Q109); intrinsic `struct S;` and `fn ...;` / `const X: T;` (Q147, Q157).
11. All twelve disambiguation notes of grammar §3 are implemented with a test each: struct literal in a condition (Q103, E105), bitwise chains (Q105, E108), range index and range borrows (Q106, Q134), closure/tuple/grouping (Q107, Q108), array literal vs array type as a call argument (Q107, Q164), neutral call arguments (Q109), `when`/`quote` as special forms (Q110), prefix `^`/`&`/`*` vs binary, `or` (non-associative, E106), item-start `test` vs `by test(...)`, `list`/`map` in dynamic files only (Q101).
12. Syntax errors carry: E104 (unbalanced token tree in `quote` or an untaken `when` branch), E105, E106 (chained comparison, chained `or`, `a or b or c` also after `or else`, and `T or E or F` in types), E107 (assignment used as an expression or chained), E108, E109, E111 (`()`, one-element tuple, one-name tuple binder, `(T,)`), E113 (reserved word as a name; `let`, `impl`, `trait`, `case`, `do` at statement/item start, naming `const`/`var`, `satisfy`), E114 (anything else, the message names the expected construct). E116: a `fn`/`fn @` with `;` instead of a body outside an `extern "C"` block, a `struct S;`, or a `const NAME: T;` without initializer, when `ParseOpts.compiler_unit` is false. E117: a rest parameter that is not the last parameter, is in a run-time `fn`, a requirement operation, an extern member or a closure.
13. A `quote_form` body and an untaken-or-taken `when` branch are captured as balanced token trees (`NK_TOKTREE`) and are not parsed by `parse_file` (Q110, §3.4); `parse_tokens` parses a token slice in a given category, with splices allowed only when `ParseOpts.splices` is set (M2 sets it for quote bodies and leaves it false for `when` branches, because §1.5 allows `$` only in a quote's token tree) (Q113, Q152 list positions, language.md §3.5 result kinds). With `ParseOpts.eager_branches` the branches of every `when` are also parsed and checked (for the conformance tests, result discarded).
14. A dynamic file (first item `pragma(dynamic);`) makes `list [` and `map {` literals `NK_DYN_LIST`/`NK_DYN_MAP` (Q101, grammar §2.8 `dyn_literal`); the file is marked by `NF_DYNAMIC` on its `NK_FILE` node (set from the file pragma or `ParseOpts.dynamic`), and `parse_tokens` takes the mode from `ParseOpts.dynamic`, which M2 sets from the unit. Inside a dynamic file `list` and `map` are reserved (grammar §1): used as a name they are E113. In other files `list` and `map` are identifiers. (M10 reads these names: `NK_FILE` + `NF_DYNAMIC`, `NK_DYN_LIST`, `NK_DYN_MAP`.)
15. The parser never reads past the token buffer, never loops, and has bounded recursion (nesting deeper than 256 is E114 "nesting too deep"). For the truncation of every example file at every 13th byte, and for every prefix of each `tests/grammar` input under 2 KiB, `scparse` exits 0 or 1 and never crashes, under ASan and UBSan.
16. Each syntax error is one `Diags` entry (code, position of the offending token, message); see Requirement 30 for recovery: parsing continues after an error and a file with errors yields no tree (Design, "Error model").
17. Contextual words (language.md §1.4, Q112) are recognised only in their positions: `requirement satisfy law` at item start, `requires ensures by` after a signature or in a satisfaction, `old` is only a name (recognised inside `ensures` by M3), `decreases` in loop headers, `diverges` in a signature's result, `where` after a signature/requirement head/satisfaction head/type head, `timeout` after `scope` and as a `select` arm, `select` at expression or statement start when followed by `{`, `cancelled` as a `select` arm, `pragma` at item start, `lifetime` after `ident :` in a parameter or generic parameter, `proof assume check all sample` in a discharge. Each word is also accepted as an ordinary identifier elsewhere, with a test per word.

AST (parent requirements 6, 7):

18. The AST is immutable after parsing: every pointer a consumer holds is `const Node *`, and the only operation that creates nodes after the parse is `ast_splice_clone` (for M2's expansion). No field is added for later phases (no `ty`, no resolution slots); later phases keep side tables keyed by `NodeId`.
19. Every node has a `NodeId`: nonzero, unique within the `Ast` (so across all units of a compilation), allocated densely in creation order, and deterministic (parsing the same text twice into two fresh `Ast`s gives equal ids and equal dumps). `ast_node(ast, id)` returns the node.
20. Every node has a `Span {file, lo, hi}` in bytes; a parent's span contains the spans of its children for parsed nodes (checked by a test over the whole grammar suite).
21. A node produced by `ast_splice_clone` has a fresh id, keeps the span of the quote text it was copied from and has `org != 0`, an `OriginId` recording the quote span, the call-site span, the macro name and the enclosing origin. `ast_diag` reports a diagnostic at the node's own span and, when `org != 0`, attaches a note at the outermost call site with M0's `diag_note` (AC-18.4, Q153), so the note stays with its primary after sorting and appears in the primary's `notes` in `--json`. Code that did not come from a file (a compile-time string) is parsed through `parse_buffer`, which registers a virtual file in the `SrcMap` so spans stay valid.
22. `scparse --dump-ast FILE` (and `ast_dump`) prints a deterministic text form, driven by the `AST_KINDS` slot table in `ast.h`, with no ids, spans or addresses by default; `--ids` and `--spans` add them. Golden `.ast` files in `tests/grammar/` pin it.
23. No node is shared between two parents (Requirement 31 clones every splice use), so `ast_visit`/`ast_children` visit every node reachable from a root exactly once, in slot order, and a test checks that the visited set equals the id range of one parse.

Conformance:

24. Every file of `experiments/prototype/tests/grammar/` is ported (Design, "Prototype tests"): the 77 `err_*` cases expect the same code and line, the 15 `ok_*` cases and the 104 former `unsup_*` cases parse, with `.ast` goldens regenerated once and reviewed against the old dumps. Parent requirement 5 ("passes unchanged") is read this way, accepted by the user (R1-D2): goldens are regenerated once, the 104 `unsup_*` E499 cases become `ok_` parse tests, and cases that use a form the grammar retired (`ok_items.sc:60`) are rewritten and listed in the stage report.
25. Every file in `spec/examples/*.sc` (5) and `book/examples/**/*.sc` (39) parses with exit 0.
26. Each of E100–E117 has at least one `err_` test per distinct trigger named in language.md §15.2 (E110, E115, E116, E117 are new; the prototype has none), checking code, line and column.
27. Each Annex A row named in this plan with an observable syntactic effect (Q101, Q103–Q113, Q120, Q121, Q126, Q134, Q141, Q146, Q147, Q149, Q151, Q152, Q153, Q156, Q157, Q164, Q167) appears in at least one test header as `// q: Qnnn` (the tag `make qcheck` of M0 reads), and `tests/qrows.d/m1.txt` lists each of them as `Qn due M1` (rows M1 cannot test as `Qn due Mk` with a reason), so `make qcheck STRICT=1 DUE=M1` checks them (R1-D8). M1's syntax tests for the adopted proposals also carry `// q: Q199`/`Q200`/`Q202`/`Q204`/`Q205`, but those rows remain `due M3`/`due M5`/`due M6` per `compiler-milestones.md` Rule 3 so M1 parse tests do not mask missing semantic tests.
28. Build and test follow M0's build layout contract: `src/syntax/*.c` compile into `$(B)/libcomp.a` by M0's wildcard (no per-area archive, no `-I` additions); `mk/syntax.mk` only adds `$(B)/tools/scparse` to `ALL_TARGETS` and the script suite to `TEST_TARGETS`; unit tests build to `$(B)/unit/test_X` and run with `make -C compiler test-unit ONLY=test_X`; M1 does not edit the Makefile; `make -C compiler test` runs the unit tests and, through M0's `tests/run.sh`, the `lex` and `grammar` areas plus the `examples` and `trunc` scripts; everything builds with `-std=c11 -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined` under GCC and Clang and runs with no sanitizer report.
29. Parsing is linear: no backtracking beyond bounded lookahead (a single forward scan to the matching close bracket for the `(` and `[` decisions of Req 11 is allowed because each token is scanned a bounded number of times per nesting level; the scans are memoised per open bracket, see Design). A 50,000-line generated file parses in under 2 seconds in a `-O0` sanitizer build.
30. Syntax errors are all reported (language.md §15.1): after a syntax error the parser resynchronises at the next statement, item or closing-delimiter boundary and continues, so a file with N independent syntax errors yields N diagnostics, each with its own code, line and column. Cascades are suppressed: no second diagnostic at the token of the previous one, none until at least one token was consumed after recovering, and at most `ParseOpts.max_errors` (default 50) per file, after which a note `too many syntax errors` is attached with `diag_note` to the last diagnostic and the file ends. A file with any lexical or syntax error still yields no tree (`parse_file` returns NULL).
31. `ast_splice_subst(ast, tmpl, org, binds, n)` clones `tmpl` like `ast_splice_clone` and replaces each `NK_SPLICE` whose name matches a binding by the bound node (single positions) or the bound node list (Q152 list positions); the first use of a binding in one expansion inserts the bound node as given (it keeps its own id, span and origin, which M2's hygiene reads), and every further use inserts `ast_splice_clone(bound, org)` (fresh ids, same spans, origin chained to the bound node's), so no node is shared and Requirements 19, 20 and 23 hold.
32. Test items (R1-D3): `test <expr> <block>` parses with any expression as the name (`NK_TEST.a`; normally an `NK_STRING`), and a `test` item is accepted wherever an item or a statement may appear; M2 reports E212 (non-literal name) and E213 (test item not at top level). `by test(...)` stays a discharge (Requirement 11).
33. `diverges` is accepted only in the result of a run-time `fn` signature (including foreign and exported functions); on a `fn @` and on a requirement operation it is E114 (R1-D7; the second is recorded in spec-issues because Q149 gives no code).
34. Adopted proposals Q199, Q200, Q202, Q204, Q205 (syntax only; meaning is M2/M3):
    - `typeof` is a contextual word: in a type position, `typeof` immediately followed by `(` parses `typeof(expr)` as `NK_TY_TYPEOF` whose child is a value expression (any expression, parsed with `p_expr`); elsewhere `typeof` is an identifier. `typeof` without `(` in a type position is an ordinary type name.
    - `enum E: T { ... }`: an optional `: type` after the enum head (after generics, before `where`) fills `NK_ENUM.underlying`; each variant may end with `= expr`, filling `NK_VARIANT.value`, also on a variant with a payload (whether that is allowed is M3's E327).
    - `vec(T, N)` and `mask(N)` need no new node: they are type applications with expression type arguments (`NK_TY_APP`, Q109); `vec`/`mask` stay identifiers elsewhere. Integer arithmetic over const parameters in a type argument (`TensorView(a, T, R - 1)`, Q205) is an expression type argument and already parses.
    - Pragmas with nested or string arguments parse through the generic `NK_PRAGMA` args: `pragma(fp(contract))`, `pragma(fp(reassoc))`, `pragma(no_restrict)`, `pragma(target_features("avx2", "fma"))`, `pragma(inline)`, `pragma(section(".data"))`; checking names and placement is M2.
    - The reserved names of Q204 (`f16`, `simd`, `restrict`, `shared`, …) and the prelude name `Held` are identifier tokens; M2 reports E209 "reserved". The keyword list stays 39 (Requirement 2).

## Design / Approach

### What carries over from the prototype

| Prototype | New home | Treatment |
|---|---|---|
| `lexer.c` (393 lines): operator table, `scan_escape`, number scanning, `E1xx` codes | `lexer.c`, `lex_num.c`, `lex_str.c`, `kw.c` | Rewritten around byte offsets and a `Token` struct; the escape validation and the number rules (G2 notes) are reused as logic. New: raw strings, `alignof`, E110, E115, duration overflow E102 as a token value, collection of all lexical errors. |
| `parser.c` 43–180 (cursor, `failc`, `expect`, `close_of`, `need_balanced`) | `parse_core.c` | Same setjmp-based error model; positions are tokens' byte offsets. |
| `parser.c` 223–560 (`type_arg`, `type_app`, `paren_type`, `type_term`, `prefix_type`, `type_r`) | `parse_type.c`, `parse_targ.c` | Lifted; the E499 gating is dropped and `type_arg` gains full expression type arguments. |
| `parser.c` 775–1068, 1285–1457 (`bin`, `or_level`, `cast_level`, `unary_`, `primary`, `special`) | `parse_bin.c`, `parse_unary.c`, `parse_primary.c` | Lifted, split by level. |
| `parser.c` 576–608 (`list_lit`), 848–884 (`dyn_list`, `dyn_map`) | `parse_array.c` | `list_lit` replaced: Q164 literal `[e1, ..., eK]` with `..`; `[N]T{...}` is retired. |
| `parser.c` 631–774 (`closure_ahead`, `closure_lit`, `group_or_tuple`, `fn_type_at`) | `parse_closure.c` | Lifted; `lambda_lit` (`(name) => { }`) dropped: it is an ordinary closure. |
| `parser.c` 1069–1170 (`type_only_ahead`, `arg_term`, `call`) | `parse_args.c` | Lifted (Q109). |
| `parser.c` 886–948 (`select_arm`, `select_expr`) | `parse_select.c` | Lifted. |
| `parser.c` 1499–1705 (`pat_*`, `pattern`) | `parse_pat.c` | Lifted; result is real pattern nodes, not `X_PAT` strings. |
| `parser.c` 1459–1498, 1782–2146 (blocks, `stmt`, `decl_core`, `gated_stmt`) | `parse_block.c`, `parse_stmt.c` | Lifted; `gated_stmt` becomes ordinary statements. |
| `parser.c` 1673–1704, 1740–1843 (`head_expr`, `arm`, `match_stmt`, `if_stmt`) | `parse_if.c` | Lifted. |
| `parser.c` 1844–1982 (`for_stmt`, `while_stmt`, `cfor_stmt`, `decreases`, `when_stmt`) | `parse_loop.c`; `when` goes to `parse_ct.c` | Lifted; `when`/`quote` become token-tree forms. |
| `parser.c` 2181–2266 (generics, `where`) | `parse_gen.c` | Lifted. |
| `parser.c` 2275–2366 (`test_domain`, `discharge`, `contract`) | `parse_contract.c` | Lifted. |
| `parser.c` 2366–2462, 2748–2840 (`params`, `fn_sig`, `fn_decl`, `extern_block`, `export_fn`) | `parse_fn.c` | Lifted; adds `diverges`, rest parameters, E116/E117. |
| `parser.c` 2462–2580 (`fields`, `struct_item`, `enum_item`, `union_item`, `typedef_item`) | `parse_decl.c` | Lifted; adds intrinsic `struct S;`. |
| `parser.c` 2580–2735 (`law_*`, `requirement_item`, `satisfy_item`) | `parse_req.c` | Lifted; the prototype law form `law n over T { e }` (`law_item`) is dropped. |
| `parser.c` 2841–3088 (`push_item`, `pragma_`, `import_call`, `item_body`, `item`, `parse_program`) | `parse_item.c`, `parse_core.c` | Lifted. |
| `ast.h`/`ast.c` | `ast.h`, `ast.c`, `ast_dump.c` | Replaced by the typed-slot tree below. Not carried: `Node.ty`, `ast_gate`, `X_UNSUPPORTED`, `Org{file,line}`, `Diag{line,msg[256]}`, the private `Arena` (M0's `arena.h` replaces it). |

Dropped prototype forms (they are not in grammar.md): `law name over T [in lo..hi] { e }`, `extern { }` without an ABI string, `(name) => { }` as a special compile-time block literal, the inferred list `[a, b]` with no expected type being a special case (it is now simply the Q164 array literal), `E499`.

### Token and lexing model

`Token` is self-contained (32 bytes) so a token slice can be kept inside the tree and parsed later: kind, keyword or punctuator id, flags, `Sym` for identifier text or decoded literal bytes, byte offsets `lo/hi`, file, and a `u64` value (integers, duration milliseconds, character scalar). Tokens live in the `Ast` arena, one `Token` array per file, ending in `TK_EOF`. `TF_SPACE_BEFORE` records preceding whitespace or a comment, so the parser can decide adjacency questions (`$name`, `fn @`, `exists (` per Open question 1) without re-reading text.

Reserved words are `TK_KW` with a `Kw` id; contextual words are `TK_IDENT` whose `Sym` equals a pre-interned member of `Words` (`ast_words(ast)->requirement`, ...), so the parser compares integers.

### The tree: shape and rules

One `Node` struct, one `NodeKind` enum, and a per-kind slot table (the `AST_KINDS` X-macro in `ast.h`, below; there is no separate `.def` file) that names the use of the five child pointers and two lists. The table is the single source for the enum, the dump, the generic traversal and the documentation, so adding or renaming a kind is one line. This keeps consumers simple (M2–M10 write `switch (n->kind)` and read `n->a`, `n->list`), keeps `ast_dump.c` and `ast_walk.c` at about 100 lines each, and makes the dump format change-proof for golden tests.

Rules the tree follows:

- **Syntax only.** `a.b.c` in an expression is `NK_DOT(NK_DOT(NK_IDENT a, b), c)`; resolution of module/type/value paths is M2 (Q128). A `path` in type position, in a requirement name or in a pattern is `NK_PATH` with one `NK_IDENT` per segment.
- **Calls are calls.** A compile-time call (`fn @`, `include`, `static_assert`) is an `NK_CALL`; method calls are `NK_CALL` over `NK_DOT`. M2 decides what each is (grammar §2.8 last paragraph).
- **Parentheses are not nodes.** A parenthesised expression or type is the inner node with `NF_PAREN` set. The flag matters: `&(a[i..j])` is not a range borrow (Q106, Q134), and `NF_PAREN` on a struct literal marks the Q103 escape.
- **Neutral terms.** A call argument or type argument that can only be a type (`[]T`, a function type, `_`, `[N]T`, `&[]T`) is wrapped in `NK_TYPE_ARG` inside `NK_CALL` arguments; any term that reads as both stays an expression node (`NK_IDENT`, `NK_CALL`, `NK_UNARY &`, `NK_TUPLE`), to be elaborated by M2/M3 against the callee's parameters (Q109). Inside the arguments of a type application (`NK_TY_APP`) there is no wrapper: each argument is any type node, `NK_LIFETIME` (only for `static`), `NK_DYN_BOUND` (when a `+` is present), or an expression node.
- **Literal nodes** carry what the lexer decoded: `NK_INT` has `val` (u64, `NF_OVERFLOW` when the literal exceeds `u64`) and `name` (source text without `_`); `NK_STRING` has the decoded bytes as `name` (`NF_RAW` for raw strings); `NK_CHAR` and `NK_DURATION` carry `val`. Range checks of integers (Q83) are M3's.
- **Tail expressions.** A block's value expression is `NK_BLOCK.a` (grammar `tail_expr`), set when an expression is directly followed by `}` without `;`, including a block-bodied form such as `match`/`if`/`when` (language.md §8.2 does not say whether such a final `if` is a statement or the tail; the parser picks the tail and flags it `NF_TAIL` so M3 can treat a void-typed tail as a statement, Open question 6).
- **Items in blocks.** Item nodes appear directly in `NK_BLOCK.list` (grammar §2.6 `stmt = ... | item`); whether the item is allowed there is semantic. In a block, `const`/`var` always become `NK_LET` (binders are possible); `NK_CONST`/`NK_VAR` are produced only at item level. A `test` item may appear in a block (Requirement 32).
- **Pragmas** (`item_pragma`) are attached in `Node.pragmas` of the item they precede; the file pragma is `NK_FILE.a`.
- **Splices.** Outside a quote category parse a `TK_SPLICE` is E103. In `parse_tokens` (splices allowed) an `NK_SPLICE` node stands where an expression, type, pattern, identifier, statement or item may stand, and in list positions for the sequence splice (Q152).

### Token trees for `when` and `quote`

`NK_QUOTE.a` and the branches of `NK_WHEN` (`b` then, `c` else) are `NK_TOKTREE` nodes holding a `TokSlice` (pointer and length into the file's token array, outer delimiters excluded) after a balance check (E104 on mismatch). Nested `when ... else when ...` forms the chain `NK_WHEN.c = NK_WHEN`. `NK_WHEN.aux` records the syntactic category (`PC_ITEMS`, `PC_STMTS`, or `PC_EXPR` for the block-valued form; `else` is required in expression position, else E114). M2 evaluates the condition, then calls `parse_tokens(ast, slice, cat, org, opts)` on the taken branch and keeps the result in its own table (the AST stays immutable). `parse_tokens` returns the node, or an `NK_SEQ` for the sequence categories (`PC_ITEMS`, `PC_STMTS`, `PC_ARGS`, ...). This is the one hook M2 needs for Q110, Q113 and Q152, and it lets the unit tests exercise every grammar area without a whole file around it.

### Source map and spliced code (parent requirement 7)

`SrcMap` already supports virtual files (`srcmap_add` copies path and text), so no change to `base/` is needed. Added in `syntax/`:

- `Origin {Span quote; Span call; OriginId parent; Sym macro}` records one expansion. `ast_origin_new` interns it in the `Ast`; `OriginId 0` means "written where it stands".
- `ast_splice_clone(ast, node, org)` deep-copies a subtree with fresh ids and sets `org` on every copied node (`ast_splice_subst` uses it for the second and later uses of a binding, Requirement 31) (nodes that already carry an origin get a chain through `parent`). Spans keep pointing at the quote text, so a diagnostic points into the macro body; `origin_call_pos` gives the outermost call site.
- `ast_diag` is the one function later milestones use to report at a node: it emits the primary diagnostic at the node's span with `diag_add` (codes from `base/codes.h`) and, if `org != 0`, attaches a note at the outermost call site with `diag_note(d, id, node_call_pos(...), "in expansion of `foreach` called here")`.

### Error model

- Lexing never stops at the first error: each lexical error gets a `Diags` entry (E100–E103, E110, E112, E115) and the offending bytes are skipped (no error token), so one run reports all of them. If a file has any, parsing is skipped.
- The parser still uses `setjmp`/`longjmp` (all scratch memory lives in a per-parse arena, so a jump leaks nothing), but a syntax error jumps to the innermost **recovery point** instead of ending the file (Requirement 30). A recovery point is two statements, never a macro around `setjmp` in a comma expression (C11 7.13.1.1 allows `setjmp` only as a whole controlling expression or one side of a comparison with a constant):

  ```c
  Recover r;
  p_rec_push(p, &r, SYNC_STMT, close);
  if (setjmp(r.jb) == 0) { n = p_stmt(p); p_rec_pop(p, &r); }
  else                   { n = p_recover(p, &r); }   /* pops r */
  ```

  Rule (stated in `parser_state.h`): all parser state that changes inside the protected region lives in `Parser` or in arena memory; a local that is modified after `setjmp` and read after a jump must be `volatile`. `test_parse_recover` recovers in a loop over many errors to exercise it. Recovery points are installed by the item loop (`p_file`, item bodies), the statement loop (`p_block`) and the delimited-list helpers (arguments, parameters, fields, arms, elements). Each has a sync set: an item point skips to the next token that can start an item at nesting depth 0 or the closing `}` of the enclosing body; a statement point to the next `;` at its depth or its closing `}`; a list point to the next `,` or its closing bracket, using the bracket-partner table so skipping never crosses an unbalanced bracket. The skipped range becomes an `NK_ERROR` node so the surrounding parse can continue; since the file has errors, no tree is returned.
- Cascade suppression: `p_fail` reports nothing when the failing token is the one of the previous diagnostic or when no token was consumed since the last recovery; after `max_errors` diagnostics a note `too many syntax errors` is attached with `diag_note` to the last diagnostic and the file ends. Ported prototype `err_` cases that now show extra diagnostics are triaged in M1c: a genuine second error gets its own `// expect:` line, a cascade is a parser bug; the case is marked `// xfail: <reason>` and listed by C70 for the fix batch that closes M1c (Execution plan).
- Messages name the construct expected and the token found (`expected ')' after arguments, found '{'`), never a bare "syntax error".

### Lookahead without backtracking (Requirement 29)

Decisions that need to see past the current token: `(` (closure, tuple, grouping, function type), `[` (array literal vs `[N]T` type term in an argument, capture list), call arguments (type-only or neutral); and the bounded ones: a method head `fn Name(...)` . vs ordinary parameters (grammar `type_head`), `ident :` label vs parameter, `satisfy(` call vs declaration (`p_satisfy_ahead`: a `satisfy` head followed by `{` or `where` after its closing paren is a declaration), `for (` C-for vs `for x`, `exists`/`forall` followed by `(`, and `r` before `"`/`#` (lexer). Each uses the prototype's bracket matching (`close_of`, `parser.c:181`) over the token array. The parser keeps one `uint32_t *close` array per file, filled by a single pass at the start of `parse_file` (and `parse_tokens`), mapping each open bracket token to its partner (and `UINT32_MAX` for unbalanced). Every lookahead is then O(1) plus a scan that stops at the first top-level `,` or at the partner, which is bounded by the group's length and happens once per group; nested groups are rescanned at most once per nesting level, and the nesting limit is 256.

### Prototype tests

`experiments/prototype/tests/grammar/` has 77 `err_*`, 15 `ok_*` (9 with `.dump`) and 104 `unsup_*` `.sc` files. In the new `compiler/tests/grammar/`:

- `err_*` keep their header (`// expect: E106 line 4`; an optional `col N` is added) and run against `scparse --parse-only`. The match is on the `FILE:LINE:COL: error: Ennn:` line that `Diags` prints (M0 requirement 8).
- `unsup_*` tested the E499 gate, which does not exist; each of the 104 now is an `ok_` parse test: the `// expect: E499` header line is replaced by a `// q:`/`// grammar:` header and a regenerated `.ast` golden. Every golden is reviewed by a worker against its source (the one-time regeneration allowed by parent requirement 5).
- `ok_*` dumps (9) are regenerated; `ok_items.sc` line 60 (`law old_style over u8 in 0..10 { x < 11 }`, a retired prototype form) is rewritten to the grammar's `law old_style(x: u8) -> x < 11 by test(0..10);`, and the `--dump` ct-pass restrictions of those files lapse (no ct pass here).
- Cases whose outcome differs under the new parser for another reason are not silently changed: the porting task reports each (code or line differs, or an `err_` now parses) and the review task decides, in `compiler/docs/spec-issues.md`, whether the test or the parser is wrong.

### Dump format (`--dump-ast`)

One node per line, indentation two spaces per level:

```
<slot>: <kind> [<name>] [=<val>] [<aux>] [+<flag>...]
```

`<slot>` is the slot label from the kind table of the parent, `-` for a list element, none for the root. `name` is printed quoted with escapes (`"main"`), `val` as `=42`, aux as the symbolic name (`binary add`), flags as `+pub +unsafe` in bit order. Slots that are NULL or empty are not printed. Example:

```
file
  items:
    - fn "main" +pub
      result: path "i32"
        segments:
          - ident "i32"
      body: block
        stmts:
          - return
            value: int "0" =0
```

`--ids` prefixes each node with `#<id>`, `--spans` appends `@L:C-L:C` (file-relative, 1-based columns). Both are off in goldens. The dump is generated from the `AST_KINDS` table in `ast.h`; there is no per-kind dump code.

### Parallelism

The parser is cut so that each file is one grammar area with no shared mutable state except the `Parser` struct fixed in the `[scaffold]` batch of stage M1b. Cross-area calls go through the entry points declared in `parser_state.h` (Interfaces). Because `parse_tokens` can start in any category, every area is testable alone from the unit tests, so test authors do not wait for the whole parser. Lexer, AST core and parser stages are separate stages with fixed headers between them; the conformance suite (M1c) is mostly authoring from the spec and can overlap the parser stage.

## Interfaces

All files are under `compiler/src/syntax/` unless noted. Names follow the Unix-C style of `src/base/`. Everything in this section is the contract the later milestones may rely on.

### `tok.h`

```c
#ifndef SC_SYNTAX_TOK_H
#define SC_SYNTAX_TOK_H
#include "base.h"
#include "intern.h"
#include "srcmap.h"

typedef enum TokKind {
    TK_EOF, TK_IDENT, TK_KW, TK_INT, TK_FLOAT, TK_DURATION, TK_CHAR, TK_STRING,
    TK_SPLICE,          /* $name: sym = name */
    TK_PUNCT, TK_UNDERSCORE             /* "_" alone */
} TokKind;

/* the 39 reserved words, alphabetical; KW_NONE = 0 */
#define KEYWORDS(X) \
    X(KW_ALIGNOF,"alignof") X(KW_AS,"as") X(KW_ASM,"asm") X(KW_BREAK,"break") X(KW_CONST,"const") \
    X(KW_CONTINUE,"continue") X(KW_DEFAULT,"default") X(KW_DEFER,"defer") X(KW_ELSE,"else") \
    X(KW_ENUM,"enum") X(KW_EXTERN,"extern") X(KW_FALSE,"false") X(KW_FN,"fn") X(KW_FOR,"for") \
    X(KW_GOTO,"goto") X(KW_IF,"if") X(KW_IN,"in") X(KW_MATCH,"match") X(KW_NULL,"null") \
    X(KW_OR,"or") X(KW_PUB,"pub") X(KW_QUOTE,"quote") X(KW_RETURN,"return") X(KW_SCOPE,"scope") \
    X(KW_SIZEOF,"sizeof") X(KW_SPAWN,"spawn") X(KW_START,"start") X(KW_STATIC,"static") \
    X(KW_STRUCT,"struct") X(KW_SWITCH,"switch") X(KW_TEST,"test") X(KW_TRUE,"true") \
    X(KW_TYPE,"type") X(KW_UNION,"union") X(KW_UNSAFE,"unsafe") X(KW_USE,"use") X(KW_VAR,"var") \
    X(KW_WHEN,"when") X(KW_WHILE,"while")

#define PUNCTS(X) \
    X(P_LPAREN,"(") X(P_RPAREN,")") X(P_LBRACK,"[") X(P_RBRACK,"]") X(P_LBRACE,"{") X(P_RBRACE,"}") \
    X(P_COMMA,",") X(P_SEMI,";") X(P_COLON,":") X(P_DOT,".") X(P_DOTDOT,"..") X(P_DOTDOTEQ,"..=") \
    X(P_ELLIPSIS,"...") X(P_ARROW,"->") X(P_FATARROW,"=>") X(P_QUESTION,"?") X(P_AT,"@") \
    X(P_PLUS,"+") X(P_MINUS,"-") X(P_STAR,"*") X(P_SLASH,"/") X(P_PERCENT,"%") X(P_AMP,"&") \
    X(P_PIPE,"|") X(P_CARET,"^") X(P_TILDE,"~") X(P_BANG,"!") X(P_SHL,"<<") X(P_SHR,">>") \
    X(P_LT,"<") X(P_LE,"<=") X(P_GT,">") X(P_GE,">=") X(P_EQEQ,"==") X(P_NE,"!=") \
    X(P_ANDAND,"&&") X(P_OROR,"||") X(P_ASSIGN,"=") X(P_PLUSEQ,"+=") X(P_MINUSEQ,"-=") \
    X(P_STAREQ,"*=") X(P_SLASHEQ,"/=") X(P_PERCENTEQ,"%=") X(P_AMPEQ,"&=") X(P_PIPEEQ,"|=") \
    X(P_CARETEQ,"^=") X(P_SHLEQ,"<<=") X(P_SHREQ,">>=")

typedef enum Kw    { KW_NONE = 0,
#define X(e, s) e,
    KEYWORDS(X)
#undef X
    KW_COUNT } Kw;
typedef enum Punct { P_NONE = 0,
#define X(e, s) e,
    PUNCTS(X)
#undef X
    P_COUNT } Punct;

enum { TF_SPACE_BEFORE = 1, TF_RAW = 2, TF_BIGINT = 4 /* int literal exceeds u64 */ };

typedef struct Token Token;
struct Token {
    uint8_t  kind;      /* TokKind */
    uint8_t  id;        /* Kw or Punct, by kind */
    uint16_t flags;     /* TF_* */
    Sym      sym;       /* ident text; splice name; int/float source text without '_'; decoded string bytes */
    uint32_t lo, hi;    /* byte offsets in the file text */
    FileId   file;
    uint64_t val;       /* int value (saturated, TF_BIGINT), duration in ms, char scalar */
};

const char *kw_name(Kw k);
const char *punct_name(Punct p);
Kw kw_lookup(const char *s, size_t n);          /* KW_NONE if not reserved */
size_t tok_dump(FILE *out, const Ast *ast, const Token *v, size_t n);   /* --tokens text, one per line; returns n */
#endif
```

(`tok_dump` takes `const Ast *`; `tok.h` forward-declares `typedef struct Ast Ast;`.)

### `lexer.h`

```c
typedef struct Ast Ast;
typedef struct TokVec { const Token *v; uint32_t n; } TokVec;      /* v[n-1] is TK_EOF; arena-owned */

/* Lexes the text of file f. Reports every lexical error to ast_diags(ast) (E100-E103, E110, E112,
   E115). Returns the tokens (also on error, errors skipped) and sets *nerr. */
TokVec lex_file(Ast *ast, FileId f, unsigned *nerr);
```

### `ast.h`

```c
#ifndef SC_SYNTAX_AST_H
#define SC_SYNTAX_AST_H
#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"
#include "diag.h"
#include "tok.h"

typedef uint32_t NodeId;                 /* 0 = none */
typedef uint32_t OriginId;               /* 0 = written where it stands */
typedef struct { FileId file; uint32_t lo, hi; } Span;
typedef struct Node Node;
typedef struct Ast Ast;
typedef struct { const Node *const *v; uint32_t n; } NodeList;
typedef struct { const Token *v; uint32_t n; } TokSlice;

/* ---- node kinds ------------------------------------------------------------------------
   X(kind, dump name, a, b, c, d, e, list, list2, aux family)
   Slot labels name the use of Node.a..e, Node.list and Node.list2 ("" = unused). Children are
   visited in slot order a,b,c,d,e,list,list2 after Node.pragmas; use spans for source order.
   name = Node.name (Sym), val = Node.val, aux = Node.aux (enum family in the last column). */
#define AST_KINDS(X) \
/* file, items */ \
X(NK_FILE,       "file",        "pragma","","","","", "items","",   AUX_NONE) \
X(NK_PRAGMA,     "pragma",      "","","","","", "args","",          AUX_NONE) /* name */ \
X(NK_IMPORT,     "import",      "path","","","","", "","",          AUX_IMPORT) /* name = alias of `use` form or 0 */ \
X(NK_BARE_PATH,  "bare-path",   "","","","","", "","",              AUX_NONE) /* name = "std/vec.sc" verbatim */ \
X(NK_CONST,      "const",       "type","init","","","", "","",      AUX_NONE) /* name; also a satisfy member */ \
X(NK_VAR,        "var",         "type","init","","","", "","",      AUX_NONE) \
X(NK_STRUCT,     "struct",      "generics","where","","","", "fields","", AUX_NONE) /* NF_INTRINSIC: `struct S;` */ \
X(NK_UNION,      "union",       "generics","where","","","", "fields","", AUX_NONE) \
X(NK_ENUM,       "enum",        "generics","where","underlying","","", "variants","", AUX_NONE) /* underlying: `: T` type or NULL (Q200) */ \
X(NK_FIELD,      "field",       "type","","","","", "","",          AUX_NONE) /* name */ \
X(NK_VARIANT,    "variant",     "value","","","","", "payload","",  AUX_NONE) /* name; value: `= e` expression or NULL (Q200) */ \
X(NK_TYPE_ALIAS, "type-alias",  "generics","type","","","", "","",  AUX_NONE) \
X(NK_GENERICS,   "generics",    "","","","","", "params","",        AUX_NONE) \
X(NK_GPARAM,     "gparam",      "type","","","","", "bounds","",    AUX_GPARAM) /* name; type for `const N: T`; bounds: lifetimes of `a: lifetime + b` */ \
X(NK_WHERE,      "where",       "","","","","", "constraints","",   AUX_NONE) \
X(NK_CONSTRAINT, "constraint",  "req","","","","", "args","",       AUX_NONE) /* `T: R` is stored as R(T) with NF_SUGAR */ \
X(NK_FN,         "fn",          "head","result","body","where","abi", "params","contracts", AUX_NONE) \
        /* name; head = NK_TYPE_HEAD for methods; body NULL for foreign/intrinsic/requirement ops; \
           abi = NK_STRING for `pub extern "C" fn`; NF_PUB NF_UNSAFE NF_CT NF_DIVERGES NF_VARIADIC \
           NF_FOREIGN NF_EXPORT NF_INTRINSIC NF_REQ_OP; params: NK_PARAM and NK_GPARAM */ \
X(NK_TYPE_HEAD,  "type-head",   "","","","","", "params","",        AUX_NONE) /* name */ \
X(NK_PARAM,      "param",       "type","","","","", "","",          AUX_NONE) /* name; NF_VAR, NF_REST (type = category) */ \
X(NK_CONTRACT,   "contract",    "expr","","","","", "","",          AUX_CONTRACT) /* expr: expr | closure | discharge */ \
X(NK_DISCHARGE,  "discharge",   "arg","","","","", "","",           AUX_DISCHARGE) /* name = ident of proof(x)/check(x); arg: string | domain */ \
X(NK_DOMAIN,     "domain",      "lo","hi","","","", "","",          AUX_DOMAIN) /* test domain; NF_INCL for ..= */ \
X(NK_EXTERN,     "extern",      "","","","","", "members","",       AUX_NONE) /* name = "C" */ \
X(NK_FOREIGN_TYPE,"foreign-type","","","","","", "","",             AUX_NONE) /* name */ \
X(NK_REQUIREMENT,"requirement", "generics","where","","","", "members","", AUX_NONE) /* name; members: NK_FN (NF_REQ_OP), NK_LAW */ \
X(NK_LAW,        "law",         "prop","discharge","","","", "params","", AUX_NONE) /* name; discharge NULL inside a requirement */ \
X(NK_SATISFY,    "satisfy",     "generics","where","req","","", "members","args", AUX_NONE) /* NF_UNSAFE; req = NK_PATH; args = types; members: NK_CONST, NK_SAT_LAW, NK_SAT_CONTRACT */ \
X(NK_SAT_LAW,    "sat-law",     "discharge","","","","", "","",     AUX_NONE) /* name */ \
X(NK_SAT_CONTRACT,"sat-contract","discharge","","","","", "","",    AUX_CONTRACT) /* requires | ensures */ \
X(NK_TEST,       "test",        "name","body","","","", "","",      AUX_NONE) /* name: any expression (normally NK_STRING); M2 reports E212/E213 */ \
X(NK_WHEN,       "when",        "cond","then","else","","", "","",  AUX_CAT) /* then/else: NK_TOKTREE; else may be NK_WHEN */ \
X(NK_ITEM_CALL,  "item-call",   "call","","","","", "","",          AUX_NONE) /* `postfix_level ;` at item level */ \
X(NK_TOKTREE,    "toktree",     "","","","","", "","",              AUX_NONE) /* Node.toks */ \
/* types */ \
X(NK_PATH,       "path",        "","","","","", "segments","",      AUX_NONE) /* name = "a.b.c"; segments: NK_IDENT */ \
X(NK_TY_APP,     "ty-app",      "head","","","","", "args","",      AUX_NONE) /* head: NK_PATH */ \
X(NK_TY_PREFIX,  "ty-prefix",   "inner","","","","", "","",         AUX_TYPFX) /* name = word for TYPFX_WORD (own, ptr, gc, ref, mut) */ \
X(NK_TY_ARRAY,   "ty-array",    "len","elem","","","", "","",       AUX_NONE) \
X(NK_TY_SLICE,   "ty-slice",    "elem","","","","", "","",          AUX_NONE) \
X(NK_TY_TUPLE,   "ty-tuple",    "","","","","", "elems","",         AUX_NONE) \
X(NK_TY_FN,      "ty-fn",       "result","","","","", "params","",  AUX_NONE) \
X(NK_TY_RESULT,  "ty-result",   "ok","err","","","", "","",         AUX_NONE) \
X(NK_TY_HOLE,    "ty-hole",     "","","","","", "","",              AUX_NONE) \
X(NK_TY_TYPEOF,  "ty-typeof",   "expr","","","","", "","",          AUX_NONE) /* typeof(e) in type position (Q199); expr is a value expression */ \
X(NK_LIFETIME,   "lifetime",    "","","","","", "","",              AUX_NONE) /* name = "static" */ \
X(NK_DYN_BOUND,  "dyn-bound",   "","","","","", "bounds","",        AUX_NONE) /* NK_PATH | NK_LIFETIME */ \
/* expressions */ \
X(NK_INT,        "int",         "","","","","", "","",              AUX_NONE) /* name, val; NF_OVERFLOW, NF_NEG (patterns) */ \
X(NK_FLOAT,      "float",       "","","","","", "","",              AUX_NONE) /* name = source text */ \
X(NK_DURATION,   "duration",    "","","","","", "","",              AUX_NONE) /* val = ms */ \
X(NK_CHAR,       "char",        "","","","","", "","",              AUX_NONE) /* val = scalar */ \
X(NK_STRING,     "string",      "","","","","", "","",              AUX_NONE) /* name = decoded bytes; NF_RAW */ \
X(NK_BOOL,       "bool",        "","","","","", "","",              AUX_NONE) /* val 0|1 */ \
X(NK_NULL,       "null",        "","","","","", "","",              AUX_NONE) \
X(NK_IDENT,      "ident",       "","","","","", "","",              AUX_NONE) /* name */ \
X(NK_SPLICE,     "splice",      "","","","","", "","",              AUX_NONE) /* name; only from parse_tokens */ \
X(NK_UNARY,      "unary",       "operand","","","","", "","",       AUX_UNOP) \
X(NK_BINARY,     "binary",      "lhs","rhs","","","", "","",        AUX_BINOP) \
X(NK_CAST,       "cast",        "expr","type","","","", "","",      AUX_NONE) \
X(NK_DOT,        "dot",         "base","","","","", "","",          AUX_NONE) /* name = field or method */ \
X(NK_TUPLE_FIELD,"tuple-field", "base","","","","", "","",          AUX_NONE) /* val = index */ \
X(NK_INDEX,      "index",       "base","index","","","", "","",     AUX_NONE) \
X(NK_RANGE_INDEX,"range-index", "base","lo","hi","","", "","",      AUX_NONE) /* lo/hi may be NULL; NF_INCL */ \
X(NK_RANGE,      "range",       "lo","hi","","","", "","",          AUX_NONE) /* for-in iterables; NF_INCL */ \
X(NK_CALL,       "call",        "callee","","","","", "args","",    AUX_NONE) /* args: expr | NK_TYPE_ARG */ \
X(NK_TYPE_ARG,   "type-arg",    "type","","","","", "","",          AUX_NONE) \
X(NK_TRY,        "try",         "operand","","","","", "","",       AUX_NONE) \
X(NK_OR,         "or",          "lhs","fallback","","","", "","",   AUX_NONE) \
X(NK_OR_ELSE,    "or-else",     "lhs","binder","handler","","", "","", AUX_NONE) /* binder: pattern or NULL */ \
X(NK_STRUCT_LIT, "struct-lit",  "type","","","","", "inits","",     AUX_NONE) /* type: ident/dot/call expr */ \
X(NK_FIELD_INIT, "field-init",  "value","","","","", "","",         AUX_NONE) /* name */ \
X(NK_TUPLE,      "tuple",       "","","","","", "elems","",         AUX_NONE) \
X(NK_ARRAY_LIT,  "array",       "","","","","", "elems","",         AUX_NONE) /* NF_ZERO_FILL: trailing `..` */ \
X(NK_CLOSURE,    "closure",     "result","body","","","", "params","captures", AUX_NONE) /* NF_HAS_CAPTURES */ \
X(NK_CAPTURE,    "capture",     "","","","","", "","",              AUX_CAPTURE) /* name */ \
X(NK_IF,         "if",          "cond","then","else","","", "","",  AUX_NONE) /* else: NK_IF | NK_BLOCK */ \
X(NK_MATCH,      "match",       "scrutinee","","","","", "arms","", AUX_NONE) \
X(NK_ARM,        "arm",         "pattern","guard","body","","", "","", AUX_NONE) /* NF_DEFAULT: pattern NULL; NF_EXPR_ARM: body is an expr */ \
X(NK_BLOCK,      "block",       "tail","","","","", "stmts","",     AUX_NONE) /* NF_TAIL on the tail when block-bodied */ \
X(NK_UNSAFE,     "unsafe",      "body","","","","", "","",          AUX_NONE) \
X(NK_SCOPE,      "scope",       "timeout","body","","","", "","",   AUX_NONE) \
X(NK_START,      "start",       "operand","","","","", "","",       AUX_NONE) \
X(NK_SPAWN,      "spawn",       "operand","","","","", "","",       AUX_NONE) \
X(NK_SELECT,     "select",      "","","","","", "arms","",          AUX_NONE) \
X(NK_SELECT_ARM, "select-arm",  "pattern","op","body","","", "","", AUX_SELOP) /* op: call, or timeout duration */ \
X(NK_QUOTE,      "quote",       "body","","","","", "","",          AUX_NONE) /* body: NK_TOKTREE */ \
X(NK_QUANT,      "quantifier",  "type","body","","","", "","",      AUX_QUANT) /* name = binder */ \
X(NK_SIZEOF,     "sizeof",      "type","","","","", "","",          AUX_NONE) \
X(NK_ALIGNOF,    "alignof",     "type","","","","", "","",          AUX_NONE) \
X(NK_DYN_LIST,   "dyn-list",    "","","","","", "elems","",         AUX_NONE) \
X(NK_DYN_MAP,    "dyn-map",     "","","","","", "entries","",       AUX_NONE) \
X(NK_MAP_ENTRY,  "map-entry",   "key","value","","","", "","",      AUX_NONE) \
/* statements */ \
X(NK_LET,        "let",         "binder","type","init","","", "","", AUX_LET) /* binder: pattern kinds BIND/WILD/TUPLE */ \
X(NK_ASSIGN,     "assign",      "place","value","","","", "","",    AUX_ASSIGNOP) \
X(NK_EXPR_STMT,  "expr-stmt",   "expr","","","","", "","",          AUX_NONE) \
X(NK_RETURN,     "return",      "value","","","","", "","",         AUX_NONE) \
X(NK_BREAK,      "break",       "","","","","", "","",              AUX_NONE) /* name = label or 0 */ \
X(NK_CONTINUE,   "continue",    "","","","","", "","",              AUX_NONE) /* name = label or 0 */ \
X(NK_DEFER,      "defer",       "body","","","","", "","",          AUX_NONE) /* name = binder of `defer (e)`; NF_ERR_DEFER */ \
X(NK_GOTO,       "goto",        "","","","","", "","",              AUX_NONE) /* name */ \
X(NK_LABEL,      "label",       "stmt","","","","", "","",          AUX_NONE) /* name */ \
X(NK_ASM,        "asm",         "","","","","", "operands","",      AUX_NONE) /* operands[0] = NK_STRING */ \
X(NK_WHILE,      "while",       "cond","body","","","decreases", "","", AUX_NONE) \
X(NK_FOR_IN,     "for-in",      "iter","body","","","decreases", "","", AUX_NONE) /* name = loop variable; iter: NK_RANGE | expr */ \
X(NK_FOR_C,      "for-c",       "init","cond","step","body","decreases", "","", AUX_NONE) /* init: NK_LET | NK_ASSIGN; step: NK_ASSIGN */ \
/* patterns (NK_PAT_BIND, NK_PAT_WILD, NK_PAT_TUPLE also serve as let binders) */ \
X(NK_PAT_WILD,   "pat-wild",    "","","","","", "","",              AUX_NONE) \
X(NK_PAT_BIND,   "pat-bind",    "","","","","", "","",              AUX_NONE) /* name: binding or unit variant/constant */ \
X(NK_PAT_LIT,    "pat-lit",     "lit","","","","", "","",           AUX_NONE) /* NK_INT (NF_NEG) | NK_CHAR | NK_BOOL | NK_STRING */ \
X(NK_PAT_RANGE,  "pat-range",   "lo","hi","","","", "","",          AUX_NONE) /* always inclusive */ \
X(NK_PAT_VARIANT,"pat-variant", "path","","","","", "args","",      AUX_NONE) /* NF_BARE: no parentheses */ \
X(NK_PAT_STRUCT, "pat-struct",  "path","","","","", "fields","",    AUX_NONE) /* NF_REST: ends in `..` */ \
X(NK_FIELD_PAT,  "field-pat",   "pattern","","","","", "","",       AUX_NONE) /* name; pattern NULL = shorthand */ \
X(NK_PAT_TUPLE,  "pat-tuple",   "","","","","", "elems","",         AUX_NONE) \
X(NK_PAT_OR,     "pat-or",      "","","","","", "alts","",          AUX_NONE) \
/* result of parse_tokens for sequence categories */ \
X(NK_SEQ,        "seq",         "","","","","", "elems","",         AUX_NONE) \
X(NK_ERROR,      "error",       "","","","","", "","",              AUX_NONE) /* skipped range after a syntax error; never in a returned tree */

typedef enum NodeKind { NK_NONE = 0,
#define X(k, dn, a, b, c, d, e, l, l2, aux) k,
    AST_KINDS(X)
#undef X
    NK_COUNT } NodeKind;

/* ---- aux enum families (Node.aux) ---- */
typedef enum { IMP_INCLUDE = 1, IMP_CINCLUDE } ImportKind;
typedef enum { GP_TYPE = 1, GP_LIFETIME, GP_CONST } GParamKind;
typedef enum { CT_REQUIRES = 1, CT_ENSURES, CT_BY } ContractKind;
typedef enum { DIS_PROOF = 1, DIS_TEST, DIS_ASSUME, DIS_CHECK } DischargeKind;
typedef enum { DOM_ALL = 1, DOM_RANGE, DOM_SAMPLE } DomainKind;
typedef enum { TYPFX_CONST = 1, TYPFX_AMP, TYPFX_CARET, TYPFX_WORD } TypePrefix;
typedef enum { UN_NEG = 1, UN_NOT, UN_BITNOT, UN_ADDR, UN_MUTADDR, UN_DEREF } UnOp;
typedef enum { BIN_ADD = 1, BIN_SUB, BIN_MUL, BIN_DIV, BIN_REM, BIN_SHL, BIN_SHR,
               BIN_BITAND, BIN_BITXOR, BIN_BITOR, BIN_LT, BIN_LE, BIN_GT, BIN_GE, BIN_EQ, BIN_NE,
               BIN_LAND, BIN_LOR } BinOp;
typedef enum { AS_SET = 1, AS_ADD, AS_SUB, AS_MUL, AS_DIV, AS_REM, AS_AND, AS_OR, AS_XOR,
               AS_SHL, AS_SHR } AssignOp;
typedef enum { CAP_MOVE = 1, CAP_REF, CAP_MUT } CaptureKind;     /* `x`, `&x`, `^x` */
typedef enum { SEL_OP = 1, SEL_RECV, SEL_TIMEOUT, SEL_CANCELLED, SEL_DEFAULT } SelectOp; /* SEL_RECV: `pat = op` */
typedef enum { Q_EXISTS = 1, Q_FORALL } QuantKind;
typedef enum { LET_CONST = 1, LET_VAR } LetKind;
/* syntactic category of NK_WHEN branches and parse_tokens (same enum as ParseCat) */

/* ---- flags (Node.flags): one bit each, global names ---- */
enum {
    NF_PUB = 1u << 0,       NF_UNSAFE = 1u << 1,     NF_CT = 1u << 2,         /* fn @ */
    NF_DIVERGES = 1u << 3,  NF_VARIADIC = 1u << 4,   NF_FOREIGN = 1u << 5,    /* extern member */
    NF_EXPORT = 1u << 6,    NF_INTRINSIC = 1u << 7,  NF_REQ_OP = 1u << 8,
    NF_VAR = 1u << 9,       NF_REST = 1u << 10,      NF_INCL = 1u << 11,
    NF_PAREN = 1u << 12,    NF_NEG = 1u << 13,       NF_ZERO_FILL = 1u << 14,
    NF_ERR_DEFER = 1u << 15,NF_DEFAULT = 1u << 16,   NF_EXPR_ARM = 1u << 17,
    NF_HAS_CAPTURES = 1u << 18, NF_FILE_PRAGMA = 1u << 19, NF_SUGAR = 1u << 20,
    NF_BARE = 1u << 21,     NF_OVERFLOW = 1u << 22,  NF_RAW = 1u << 23,
    NF_TAIL = 1u << 24,     NF_DYNAMIC = 1u << 25,   NF_REST_SPLICE = 1u << 26 /* reserved for M2 */
};

struct Node {
    uint16_t kind;                 /* NodeKind */
    uint16_t aux;                  /* per-kind enum, see AST_KINDS */
    uint32_t flags;                /* NF_* */
    NodeId   id;                   /* nonzero, unique in the Ast */
    OriginId org;                  /* 0 unless made by ast_splice_clone */
    Span     span;
    Sym      name;                 /* identifier, operator word, literal text/bytes; 0 = none */
    uint64_t val;                  /* NK_INT, NK_CHAR, NK_DURATION, NK_BOOL, NK_TUPLE_FIELD */
    const Node *a, *b, *c, *d, *e;
    NodeList list, list2, pragmas;
    TokSlice toks;                 /* NK_TOKTREE only */
};

typedef struct Origin { Span quote; Span call; OriginId parent; Sym macro; } Origin;
typedef struct Words {             /* pre-interned contextual words */
    Sym requirement, satisfy, law, requires, ensures, by, old, decreases, where, timeout, pragma,
        lifetime, exists, forall, diverges, select, cancelled, list, map, proof, assume, check,
        all, sample, dynamic;
} Words;

Ast *ast_new(Arena *arena, Interner *in, SrcMap *sm, Diags *diags);
void ast_free(Ast *ast);                                   /* frees the id table; arena is the caller's */
Arena *ast_arena(const Ast *ast);        Interner *ast_interner(const Ast *ast);
SrcMap *ast_srcmap(const Ast *ast);      Diags *ast_diags(const Ast *ast);
const Words *ast_words(const Ast *ast);
const Node *ast_node(const Ast *ast, NodeId id);           /* NULL if out of range */
NodeId ast_max_id(const Ast *ast);

const char *nk_name(NodeKind k);         /* dump name */
const char *nk_slot(NodeKind k, int slot);   /* slot 0..4 = a..e, 5 = list, 6 = list2; "" if unused */
const char *aux_name(NodeKind k, unsigned aux);  /* symbolic name or NULL */
const char *node_text(const Ast *ast, Sym s);    /* NUL-terminated, never NULL (empty for 0) */

OriginId ast_origin_new(Ast *ast, Span quote, Span call, OriginId parent, Sym macro);
const Origin *ast_origin(const Ast *ast, OriginId id);
const Node *ast_splice_clone(Ast *ast, const Node *n, OriginId org);   /* deep copy, fresh ids */
typedef struct SpliceBind { Sym name; const Node *node; NodeList list; } SpliceBind;  /* node, or list for Q152 list positions */
const Node *ast_splice_subst(Ast *ast, const Node *tmpl, OriginId org, const SpliceBind *binds, size_t n);
                                     /* clone tmpl with org; NK_SPLICE named in binds replaced by the bound node/list:
                                        first use inserted as is, every further use as ast_splice_clone (no shared nodes) */
Pos node_pos(const Node *n);                               /* {file, span.lo} */
Pos node_call_pos(const Ast *ast, const Node *n);          /* outermost call site, or node_pos if org == 0 */
void ast_diag(const Ast *ast, Severity sev, unsigned code, const Node *at, const char *fmt, ...);
                                     /* diag_add at the node, plus diag_note at node_call_pos when org != 0 */

typedef int (*AstVisitFn)(const Node *n, int depth, void *ud);   /* return nonzero to skip children */
void ast_children(const Node *n, void (*f)(const Node *child, const char *slot, void *ud), void *ud);
void ast_visit(const Node *root, AstVisitFn pre, AstVisitFn post, void *ud);

enum { DUMP_IDS = 1, DUMP_SPANS = 2 };
void ast_dump(FILE *out, const Ast *ast, const Node *root, unsigned opts);
#endif
```

`Node` is 144 bytes; this is deliberate (one struct, no unions) and not to be optimised in M1.

### `lit.h` (literal decoding for M3 and M6)

```c
bool lit_int_fits(const Node *n, unsigned bits, bool is_signed);   /* value 0..2^bits-1 (unsigned) or 0..2^(bits-1)-1 (signed) */
bool lit_int_fits_neg(const Node *n, unsigned bits);              /* literal under unary '-': up to 2^(bits-1) (Q83) */
double lit_float_value(const Ast *ast, const Node *n);            /* strtod of the source text; locale-free */
size_t lit_escape(FILE *out, const char *bytes, size_t n);        /* printable escaped form, used by dumps and diagnostics */
```

### `parser.h` (public)

```c
typedef enum ParseCat {
    PC_FILE, PC_ITEM, PC_ITEMS, PC_STMT, PC_STMTS, PC_BLOCK, PC_EXPR, PC_TYPE, PC_PATTERN, PC_IDENT,
    PC_PARAMS,        /* fn parameters incl. generic ones: comma list */
    PC_ARGS,          /* call arguments, neutral terms */
    PC_TYPE_ARGS, PC_CONSTRAINTS, PC_FIELD_INITS, PC_ARRAY_ELEMS, PC_TUPLE_ELEMS, PC_ARMS
} ParseCat;                             /* the list positions are those of Q152 */

typedef struct ParseOpts {
    bool compiler_unit;     /* intrinsic declarations allowed (prelude/*, std/meta, std/target, std/setjmp) */
    bool eager_branches;    /* also parse the branches of `when` (conformance tests) */
    bool dynamic;           /* dynamic mode (Q101); parse_file also sets it from the file pragma; parse_tokens takes it from here */
    bool splices;           /* parse_tokens: NK_SPLICE allowed (quote bodies only; E103 otherwise) */
    unsigned max_errors;    /* syntax diagnostics per file before giving up; 0 = 50 */
} ParseOpts;

/* All return NULL after reporting every syntax error (with recovery, Requirement 30) or the lexical errors. */
const Node *parse_file(Ast *ast, FileId f, const ParseOpts *o);          /* NK_FILE */
const Node *parse_buffer(Ast *ast, const char *path, const char *text, size_t len, const ParseOpts *o);
                                                /* registers a virtual file, then parse_file */
const Node *parse_tokens(Ast *ast, const Token *v, uint32_t n, ParseCat cat, OriginId org,
                         const ParseOpts *o);   /* splices iff o->splices; NK_SEQ for sequence categories;
                                                   org is stored on every node; n tokens, no TK_EOF needed */
```

### `parser_state.h` (internal, shared by the `parse_*.c` files; fixed in M1b `[scaffold]`)

```c
#include <setjmp.h>
#include "ast.h"
#include "parser.h"

typedef struct NodeBuf { const Node **v; uint32_t n, cap; } NodeBuf;   /* scratch, in p->tmp */

typedef struct Parser {
    Ast *ast;  Arena *tmp;                  /* tmp: scratch arena, freed at exit */
    const ParseOpts *opts;
    const Token *t;  uint32_t n, i;         /* token array and cursor */
    const uint32_t *close;                  /* close[i] = index of the partner of bracket token i, UINT32_MAX if none */
    FileId file;  OriginId org;
    uint8_t splices;                        /* parse_tokens: NK_SPLICE allowed */
    uint8_t nostruct;                       /* cond_expr: a '{' after the expression opens the block (Q103) */
    uint8_t guard;                          /* inside a match guard: `(x) =>` ends the guard */
    uint8_t dynamic;                        /* list[ and map{ are literals (Q101) */
    uint8_t in_extern, in_req, in_ct_fn;    /* member/operation contexts for E116/E117 */
    uint8_t first_item;                     /* the next item is the first of the file (file pragma) */
    const Node *paren;                      /* last NF_PAREN expression, for &(a[i..j]) */
    unsigned depth;                         /* nesting guard, 256 */
    struct Recover *rec;                    /* innermost recovery point; p_fail longjmps to it */
    unsigned nerr;  uint32_t last_err_tok;  /* cascade suppression */
    uint8_t consumed;                       /* a token was taken since the last recovery */
} Parser;

/* -- parse_recover.c: recovery points (Requirement 30) -- */
typedef enum SyncSet { SYNC_ITEM, SYNC_STMT, SYNC_LIST } SyncSet;
typedef struct Recover { jmp_buf jb; struct Recover *up; SyncSet set; uint32_t close; } Recover;
                                           /* close: index of the closing bracket bounding the skip */
/* Use: p_rec_push(p, &r, s, cl); if (setjmp(r.jb) == 0) { ...; p_rec_pop(p, &r); } else { n = p_recover(p, &r); }
   (two statements; setjmp only as the whole `if` condition compared with 0, C11 7.13.1.1).
   Rule: state changed inside the region lives in Parser or the arena; a local changed after setjmp
   and read after the jump must be volatile. */
void p_rec_push(Parser *p, Recover *r, SyncSet s, uint32_t close);
void p_rec_pop(Parser *p, Recover *r);
const Node *p_recover(Parser *p, Recover *r);    /* after the jump: pop r, skip to the sync set, return NK_ERROR */
bool p_should_report(Parser *p);                 /* cascade rule; also counts max_errors */

/* -- parse_core.c: cursor, errors, helpers -- */
const Token *p_peek(Parser *p);                   const Token *p_peekn(Parser *p, uint32_t k);
const Token *p_take(Parser *p);                   const Token *p_prev(Parser *p);
bool p_at(Parser *p, Punct id);                   bool p_at_kw(Parser *p, Kw id);
bool p_at_word(Parser *p, Sym word);              /* contextual identifier */
bool p_accept(Parser *p, Punct id);               bool p_accept_kw(Parser *p, Kw id);
const Token *p_expect(Parser *p, Punct id);       const Token *p_expect_kw(Parser *p, Kw id);
Sym p_ident(Parser *p);                           /* identifier, E113 if reserved, E114 otherwise */
_Noreturn void p_fail(Parser *p, unsigned code, const Token *at, const char *fmt, ...);  /* reports if p_should_report, then longjmps to p->rec */
_Noreturn void p_unexpected(Parser *p, const char *want);          /* E114 "expected WANT, found TOK" */
void p_check_foreign_word(Parser *p, const Token *t);              /* E113 let/impl/trait/case/do, E109 switch */
Node *p_node(Parser *p, NodeKind k, const Token *start);           /* allocates in the Ast arena, assigns id and span.lo */
Node *p_node_at(Parser *p, NodeKind k, uint32_t lo);
const Node *p_end(Parser *p, Node *n);                             /* span.hi = end of last consumed token; returns n */
void p_buf_push(Parser *p, NodeBuf *b, const Node *n);
NodeList p_freeze(Parser *p, NodeBuf *b);                          /* copy into the Ast arena */
void p_enter(Parser *p);  void p_leave(Parser *p);                 /* depth guard */

/* -- parse_ct.c -- */
const Node *p_when(Parser *p, ParseCat cat);       /* at `when`; expression position requires else (E114) */
const Node *p_quote(Parser *p);                    /* at `quote` */
const Node *p_toktree(Parser *p);                  /* at `{`: balanced token tree, E104; consumes the braces */
const Node *p_splice(Parser *p);                   /* at TK_SPLICE: E103 unless p->splices */

/* -- parse_type.c, parse_targ.c -- */
const Node *p_type(Parser *p);                     /* grammar `type` */
const Node *p_cast_type(Parser *p);                /* type after `as`: no `T or E` (Open question 2) */
const Node *p_path(Parser *p);                     /* NK_PATH */
const Node *p_type_arg(Parser *p);                 /* one type_arg: type | lifetime | const_expr | dyn_bound */
NodeList p_type_args(Parser *p);                   /* after `(`, up to and including `)` */
bool p_type_start(const Token *t);                 /* can begin a type */

/* -- parse_bin.c, parse_unary.c, parse_primary.c -- */
const Node *p_expr(Parser *p);                     /* grammar `expr` (struct literals allowed) */
const Node *p_cond_expr(Parser *p);                /* expr_nostruct */
const Node *p_lor_level(Parser *p);                /* range_bound */
const Node *p_unary(Parser *p);                    /* prefix_level */
const Node *p_postfix(Parser *p);                  /* postfix_level */
const Node *p_primary(Parser *p);

/* -- parse_array.c, parse_closure.c, parse_args.c, parse_select.c -- */
const Node *p_array_lit(Parser *p);                /* at `[` */
const Node *p_dyn_literal(Parser *p);              /* at `list` or `map`, dynamic only */
const Node *p_paren(Parser *p);                    /* at `(`: grouping | tuple | closure */
const Node *p_closure_at(Parser *p);               /* at the `(` of a known closure */
bool p_closure_ahead(Parser *p);                   /* the group at `(` is followed by use / -> / => */
NodeList p_args(Parser *p);                        /* after `(`, up to and including `)` */
const Node *p_arg_term(Parser *p);
const Node *p_select(Parser *p);                   /* at `select` followed by `{` */

/* -- parse_pat.c -- */
const Node *p_pattern(Parser *p);                  /* or_pattern */
const Node *p_binder(Parser *p);                   /* ident | _ | (binder, ...) */

/* -- parse_block.c, parse_stmt.c, parse_if.c, parse_loop.c -- */
const Node *p_block(Parser *p);                    /* `{ stmts [tail] }` */
const Node *p_fn_body(Parser *p);
const Node *p_stmt(Parser *p);                     /* one statement (items included); NULL for `;` */
const Node *p_if(Parser *p);                       /* at `if` */
const Node *p_match(Parser *p);                    /* at `match` */
const Node *p_while(Parser *p);   const Node *p_for(Parser *p);   /* at the keyword */
const Node *p_decreases(Parser *p);                /* optional; NULL if absent */

/* -- parse_item.c, parse_gen.c, parse_decl.c, parse_fn.c, parse_contract.c, parse_req.c -- */
const Node *p_file(Parser *p);
const Node *p_item(Parser *p);                     /* { item_pragma } item_body */
const Node *p_item_body(Parser *p, bool pub);
const Node *p_generics(Parser *p);                 /* `( generic_param, ... )` */
const Node *p_gparam(Parser *p);
const Node *p_where(Parser *p);                    /* NULL if no `where` */
const Node *p_type_head(Parser *p);
const Node *p_struct(Parser *p, bool pub);  const Node *p_enum(Parser *p, bool pub);
const Node *p_union(Parser *p, bool pub);   const Node *p_type_alias(Parser *p, bool pub);
const Node *p_fn(Parser *p, bool pub);             /* fn, fn @, method, foreign (p->in_extern), export */
NodeList p_params(Parser *p);                      /* after `(`, up to and including `)` */
void p_contracts(Parser *p, NodeBuf *out);         /* { requires | ensures | by } */
const Node *p_discharge(Parser *p);
const Node *p_requirement(Parser *p, bool pub);
const Node *p_satisfy(Parser *p);   bool p_satisfy_ahead(Parser *p, uint32_t k);
const Node *p_law(Parser *p, bool pub, bool in_req);
const Node *p_extern_block(Parser *p);
```

### Library entry points summary (for M2–M10)

- Build the context once: `Ast *ast = ast_new(arena, interner, srcmap, diags)`; one `Ast` per compilation, shared by all units. (M1's `parse` stage creates one `Ast` per input file, so ids restart per file there; M2 moves the `Ast` into `Sema`/`Session`, after which Requirement 19's uniqueness across units holds.)
- Parse a unit: `parse_file(ast, srcmap_add(...), &opts)`; `opts.compiler_unit` is true for the prelude and the units on the list of `spec/modules-and-tooling.md` §5.
- Expand: take `NK_QUOTE.a->toks` (or a `when` branch), parse with `parse_tokens(...)` (`opts.splices` true for quote bodies only) and substitute with `ast_splice_subst(ast, tmpl, ast_origin_new(...), binds, n)`. The two positions of every diagnostic come from `ast_diag`.
- Traverse: `ast_visit`, `ast_children`; look up by id: `ast_node`. Keep per-node data in arrays indexed by `NodeId` up to `ast_max_id`.
- Debug: `ast_dump(stdout, ast, root, 0)`.

### Test tool and runner

`$(B)/tools/scparse [--tokens | --dump-ast | --parse-only] [--ids] [--spans] [--compiler-unit] [--eager] [--cat CAT -e TEXT] FILE`: prints to stdout, diagnostics to stderr in the human form of `Diags` (`path:line:col: error: Ennn: message`); exit 0 ok, 1 on diagnostics, 2 on usage or I/O errors. `--cat CAT -e TEXT` parses TEXT with `parse_buffer`+`parse_tokens` in a category (CAT is the lowercase `PC_` suffix, e.g. `expr`, `type`, `pattern`, `args`), used by the unit tests and by reviewers.

Conformance tests run through M0's runner (`sh tests/run.sh lex grammar`); M1 adds no runner and no directive. M1's one designated `tests/lib/mode.sh` edit (task A05) adds the `parse` mode: run `$SAFEC --parse-only` with the test's `// flags:`, or `--dump-ast`/`--dump-tokens` for `// dump: ast|tokens`. Areas and modes:
- `tests/lex/` (`mode` = `parse`): `err_*.sc` with `// expect: E1xx line N [col C]` for lexical errors; `ok_*.sc` with `// dump: tokens` compare `safec --dump-tokens` to `NAME.tokens` (format of `tok_dump`).
- `tests/grammar/` (`mode` = `parse`): `ok_*.sc` (exit 0; with `// dump: ast` the `safec --dump-ast` output equals `NAME.ast`), `err_*.sc` (one `// expect:` line per diagnostic; with recovery a file may expect several), `// flags: --compiler-unit` or `--eager` pass options (there is no `// opts:` key; the runner ignores unknown keys and `check_codes.sh` rejects them).
- Goldens are regenerated with `sh tests/run.sh --update grammar` (M0); M1 adds no `--regen`.
- `tests/grammar/examples.sh` (every `spec/examples/*.sc` and `book/examples/**/*.sc` parses; it finds the repository root through `$SAFEC_REPO`, which the make targets export, defaulting to `$(cd "$(dirname "$0")/../../.." && pwd)`) and `tests/grammar/trunc.sh` (truncations at every 13th byte exit 0 or 1 and never crash) are hooked into `make test` through `TEST_TARGETS` in `mk/syntax.mk`.
- Test headers carry `// q: Qnnn[, Qnnn]` (Annex A rows, read by `make qcheck`) and the informational `// grammar: 2.8 postfix_level` (ignored by the runner). `tests/qrows.d/m1.txt` (one task, C60) lists the rows M1 covers as `Qn due M1` and the rows it cannot test as `Qn due Mk` with a reason (R1-D8).

Driver rows (task A06, M1's one designated driver task under M0's driver map): fields in M1's marked section of `Options` in `src/driver/options.h`; option rows `--parse-only`, `--dump-ast`, `--dump-tokens`, `--compiler-unit`, `--eager`, `--ids`, `--spans` in `src/driver/options.c` (with `opt_set_bool`); one `parse` row in the stage table of `src/driver/pipeline.c`, implemented in `src/driver/stage_parse.c` (task A31). No `cmds.c` row: `check`/`compile` already run the pipeline (M0c).

Assumed from M0 (`docs/plans/compiler-m0-scaffold.md`): the build layout contract (`libcomp.a` wildcard, `$(B)/unit/`, `test-unit ONLY=`, include rule, `SAFEC_REPO`); `base/codes.h` (`E_100` … `E_117`); `diag_add`, `diag_note` and `diags_print`; `srcmap_add` copying text so virtual buffers work; `intern` accepting NUL bytes; `Arena`; `tests/unit/harness.h`; `vec.h`; the `-include mk/*.mk` rule with `TEST_TARGETS`; `tests/run.sh` with the `parse` mode, `// dump:` goldens and `--update`; the driver's option and stage tables; `tests/qrows.d/`; `docs/spec-issues.md` (created by M0a).

Reconciliation note: `safec` itself is M0c's; M1 registers the parse stage and its flags, M2 adds `--check` and the later stages.

## Execution plan

Stage order: **M1a** (foundation) then **M1b** (parser) then **M1c** (conformance). Each stage ends with `make -C compiler test` green and is mergeable alone.

Overlap, in order of benefit:
- M1a needs only M0a and M0b, except A06, A31, A47 and A48, which edit or run the M0c driver and need M0c merged: dispatch them only after M0c merges (if M0c is not merged when M1a's other tasks finish, the stage waits for it).
- M1b starts after the whole of M1a is merged (B10 edits A22's `parse_core.c`, and every `mk` build needs M1a's sources).
- M1c's `[scaffold]` and `[code-1]` batches (authoring tests from the spec) touch only `tests/grammar/` and `docs/`, so they can run beside M1b. M1c `[code-2]` (port and triage, needs a working parser) and `[test]` run after M1b.
- With a single pool, run M1a → M1b → M1c.

Conventions for the tables: paths are under `compiler/`. "done when" commands run from the repository root. `mk` stands for `make -C compiler`. A unit test file `tests/unit/test_X.c` is built to `$(B)/unit/test_X` and run by `mk test-unit ONLY=test_X` (M0 contract). `make -C compiler` (target `all`) builds `libbase.a`, `libcomp.a` (which includes `src/syntax/*.c`), `$(B)/safec` and, through `ALL_TARGETS`, `$(B)/tools/scparse`. Fix batches: a ported or new case that fails because of a parser bug is marked `// xfail: <reason>` so the stage stays green; C70 lists them, the orchestrator runs one fix batch inside M1c (not counted in the 34 tasks) that removes the marks, and the stage closes only when no M1 `// xfail:` remains.

### Stage M1a: foundation (lexer, AST core, dump, test tool, driver parse stage). 34 tasks, pool 5

Prerequisites: M0a and M0b merged; additionally M0c merged for A06, A31, A47, A48.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A01 | scaffold | `mk/syntax.mk` CREATE (M0 rule: no Makefile edit; follows the build layout contract): `ifneq ($(wildcard tools/scparse.c),)` `ALL_TARGETS += $(B)/tools/scparse` `endif` built from `tools/scparse.c` with `$(LIBCOMP) $(LIBBASE)` (guarded so `mk` stays green before `A30` creates `tools/scparse.c`; `src/syntax/*.c` are in `libcomp.a` by M0's wildcard, no archive or `-I` of its own); target `hdrcheck` compiles every `src/*/*.h` alone; `TEST_TARGETS += test-syntax-scripts` (runs `tests/grammar/examples.sh` and `trunc.sh` when present) | — | `mk && mk hdrcheck` |
| A02 | scaffold | `src/syntax/tok.h` CREATE (Interfaces, verbatim), `src/syntax/lexer.h` CREATE | — | `mk hdrcheck` |
| A03 | scaffold | `src/syntax/ast.h` CREATE (Interfaces, verbatim; includes `tok.h`) | — | `mk hdrcheck` |
| A04 | scaffold | `src/syntax/parser.h`, `src/syntax/lit.h` CREATE; private headers `src/syntax/ast_priv.h` (`void words_init(Interner*, Words*); Node *ast_alloc(Ast*, NodeKind, Span);` assigns the next id; `Node *` is writable only inside `syntax/`) and `src/syntax/lex_priv.h` (`size_t lex_number(LexCtx*, ...)`, `lex_string`, `lex_raw`, `lex_char`: each scans one literal at offset `i`, appends one `Token`, reports errors through the context) CREATE, with `LexCtx {Ast*; FileId; const char *text; size_t len; TokBuf; unsigned nerr;}` | — | `mk hdrcheck` |
| A05 | scaffold | `tests/lib/mode.sh` EDIT (M1's one designated edit: the `parse` mode, Test tool and runner); `tests/lex/mode` and `tests/grammar/mode` CREATE (`parse`); `tests/grammar/examples.sh` and `tests/grammar/trunc.sh` CREATE | — | `sh -n compiler/tests/grammar/examples.sh && sh -n compiler/tests/grammar/trunc.sh` |
| A06 | scaffold | `src/driver/options.h` EDIT (fields in M1's marked `Options` section: `parse_only`, `dump_ast`, `dump_tokens`, `compiler_unit`, `eager`, `ids`, `spans`), `src/driver/options.c` EDIT (rows for them with `opt_set_bool`), `src/driver/pipeline.c` EDIT (row `parse` → `stage_parse`), `src/driver/stage_parse.h` CREATE, and stub `src/driver/stage_parse.c` CREATE (returns 0 so `build/safec` links cleanly until `A31` replaces it); M1's one designated driver task | M0c merged | `mk` |
| A10 | code-1 | `src/syntax/kw.c` CREATE: `kw_name`, `punct_name`, `kw_lookup` (sorted table), and `words_init` | A03, A04 | `mk` |
| A11 | code-1 | `src/syntax/lexer.c` CREATE: `lex_file` driver: BOM, whitespace/CRLF, comments (E100 unterminated), identifiers/keywords/`_`, punctuators by longest match, `#` E110 with form hint, `@` E112, `$name` splice and E103, calls `lex_number`, `lex_string`, `lex_raw`, `lex_char`  (declared in `lex_priv.h`), non-ASCII E100, all errors collected | A02, A03 | `mk` |
| A12 | code-1 | `src/syntax/lex_num.c` CREATE: ints (bases, `_`, `TF_BIGINT`), floats, tuple-index rule, E101, durations and E102 | A02 | `mk` |
| A13 | code-1 | `src/syntax/lex_str.c` CREATE: strings, chars, escapes (`\u{}` chars only), raw strings (`n` hashes, newline normalisation, E115), E100 | A02 | `mk` |
| A14 | code-1 | `src/syntax/ast.c` CREATE: `ast_new/free`, accessors, id table, `ast_alloc`, `ast_node`, `ast_max_id`, `node_pos`, `node_text` | A03 | `mk` |
| A15 | code-1 | `src/syntax/ast_names.c` CREATE: `nk_name`, `nk_slot`, `aux_name` (tables from `AST_KINDS` and the aux families), flag name table | A03 | `mk` |
| A16 | code-1 | `src/syntax/ast_dump.c` CREATE: generic table-driven dump as specified | A03 | `mk` |
| A17 | code-1 | `src/syntax/ast_walk.c` CREATE: `ast_children`, `ast_visit` | A03 | `mk` |
| A18 | code-1 | `src/syntax/origin.c` CREATE: `ast_origin_new/ast_origin`, `ast_splice_clone`, `node_call_pos` | A03 | `mk` |
| A19 | code-1 | `src/syntax/ast_diag.c` CREATE: `ast_diag`: primary with `diag_add` (codes from `base/codes.h`), call-site note attached with `diag_note` | A03 | `mk` |
| A20 | code-1 | `src/syntax/lit.c` CREATE: `lit_int_fits`, `lit_int_fits_neg`, `lit_float_value`, `lit_escape` | A04 | `mk` |
| A21 | code-1 | `src/syntax/tok_dump.c` CREATE: `tok_dump` (format: `L:C kind id/text =val flags` per line) | A02 | `mk` |
| A22 | code-1 | `src/syntax/parse_core.c` CREATE: stub `parse_file`/`parse_buffer`/`parse_tokens` that report E114 "parser not implemented" and return NULL (replaced by B10) | A03, A04 | `mk` |
| A23 | code-1 | `src/syntax/splice_subst.c` CREATE: `ast_splice_subst` (Requirement 31): clone with `org`, replace bound `NK_SPLICE` nodes and list splices; first use of a binding inserted as given, every further use as `ast_splice_clone` (no shared nodes; calls `ast_splice_clone` through `ast.h`) | A03 | `mk` |
| A30 | code-2 | `tools/scparse.c` CREATE: argument parsing, `--tokens`, `--dump-ast`, `--parse-only`, `--cat`, flags, exit codes, diagnostics via `diags_print` | A11, A16, A21 | `mk && printf '1 + 2\n' \| compiler/build/tools/scparse --tokens -` (or on a temp file; parser is stubbed until M1b) |
| A31 | code-2 | `src/driver/stage_parse.c` EDIT (replaces A06's stub; needs M0c): the `parse` stage of `safec`: lex + `parse_file` per input with the `ParseOpts` from the options, `--dump-tokens` (`tok_dump`), `--dump-ast` (`ast_dump`, `--ids`/`--spans`), BOM skipped before `srcmap_add` (Requirement 1), exit status through the session diagnostics | A06, A11, A16, A21 | `mk && f=$(mktemp /tmp/scXXXX.sc) && printf 'fn main() -> i32 { return 0; }\n' > "$f" && compiler/build/safec --dump-tokens "$f" && rm -f "$f"` |
| A40 | test | `tests/unit/test_lex_basic.c` CREATE: idents, all 39 keywords and `KW_COUNT - 1 == 39`, all punctuators (longest match), comments, BOM (not counted in line-1 columns), CRLF offsets, `_` vs `_x`, E103/E110/E112 | A11 | `mk test-unit ONLY=test_lex_basic` |
| A41 | test | `tests/unit/test_lex_num.c` CREATE: ints, floats, `t.0.1`, `0..n`, durations, E101/E102 cases | A12 | `mk test-unit ONLY=test_lex_num` |
| A42 | test | `tests/unit/test_lex_str.c` CREATE: escapes, chars, raw strings (`r"`, `r#"`, `r##"`, multi-line CRLF, NUL), `r` as ident, E100/E115, invalid UTF-8 inside a comment, string and raw string (E100) | A13 | `mk test-unit ONLY=test_lex_str` |
| A43 | test | `tests/unit/test_ast_core.c` CREATE: ids nonzero/unique/dense, `ast_node`, two parses of the same text give equal ids (uses a hand-built tree via `ast_alloc`), `nk_name`/`nk_slot` defined for every kind, flag names unique | A14, A15 | `mk test-unit ONLY=test_ast_core` |
| A44 | test | `tests/unit/test_ast_dump.c` CREATE: hand-built tree against the example dump text, `DUMP_IDS`, `DUMP_SPANS`, every kind dumps without crashing | A16 | `mk test-unit ONLY=test_ast_dump` |
| A45 | test | `tests/unit/test_ast_origin.c` CREATE: `ast_splice_clone` ids/origin/spans, nested origins, `node_call_pos`, `ast_diag` yields the primary with the note attached (human and `--json` form: the note is in the primary's `notes`), `ast_visit` visits each node once | A17, A18, A19 | `mk test-unit ONLY=test_ast_origin` |
| A46 | test | `tests/unit/test_lit.c` CREATE | A20 | `mk test-unit ONLY=test_lit` |
| A47 | test | (needs M0c) `tests/lex/ok_*.sc` with `// dump: tokens` and `.tokens` goldens CREATE (about 12: idents/keywords, punctuators, numbers, durations, strings, raw strings, comments, CRLF, splice, spacing flags); `ok_smoke.sc` | A30, A31 | `sh compiler/tests/run.sh lex` |
| A48 | test | (needs M0c) `tests/lex/err_*.sc` CREATE (about 16): E100 ×5 triggers, E101 ×3, E102, E103, E110 ×3, E112, E115 ×2 | A31 | `sh compiler/tests/run.sh lex` |
| A49 | test | `tests/unit/test_splice_subst.c` CREATE: single and list substitution, unbound splices copied, first use keeps ids/spans/origins, a doubly used binding (`const a = $x; use($x)`) gives two distinct subtrees with fresh ids on the second, `ast_visit` visits each once, nested templates | A18, A23 | `mk test-unit ONLY=test_splice_subst` |
| A60 | review | read-only review of `lexer.c`, `lex_*.c`, `kw.c` against grammar §1, language.md §1, §5, requirements 1–8: report list | A40–A49 | report |
| A61 | review | read-only review of `ast.h` against this plan's Interfaces and `ast_dump.c` against the dump format: report list | A40–A49 | report |

Batch widths: scaffold 6, code-1 14, code-2 2 (A30, A31; the unit tests A40–A46 need no tool and can be scheduled beside them), test 10, review 2. Critical path: A03 → A14/A16 → A31 → A47.

### Stage M1b: parser. 39 tasks, pool 6

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B01 | scaffold | `src/syntax/parser_state.h` CREATE (Interfaces, verbatim) | M1a merged | `mk hdrcheck` |
| B02 | scaffold | `tests/unit/parse_util.h` CREATE: `parse_dump(const char *src, ParseCat cat, unsigned opts)` returning a malloc'd dump string through `open_memstream`; `parse_err(src, cat, &code, &line, &col)`; `CHECK_DUMP(src, cat, expected)` macro | M1a merged | `mk hdrcheck` (header compile) |
| B10 | code-1 | `src/syntax/parse_core.c` EDIT (replaces the A22 stub, merged with M1a): `p_peek … p_leave`, `p_fail` (report if `p_should_report`, longjmp to `p->rec`), bracket-partner table, category dispatch of `parse_tokens` (`opts.splices`, `opts.dynamic`), `parse_file` (BOM skip, lex, bail on lexical errors, file pragma and `NF_DYNAMIC` on `NK_FILE`), `parse_buffer`, depth guard | B01, A22 | `mk` |
| B11 | code-1 | `src/syntax/parse_ct.c` CREATE: `p_when`, `p_quote`, `p_toktree` (E104), `p_splice` (E103 unless `p->splices`), `eager_branches` | B01 | `mk` |
| B12 | code-1 | `src/syntax/parse_type.c` CREATE: `p_type`, `p_cast_type`, `p_path`, prefix types, tuple/grouping/function type, `T or E` (E106), `_`, `typeof(expr)` as `NK_TY_TYPEOF` (Requirement 34) | B01 | `mk` |
| B13 | code-1 | `src/syntax/parse_targ.c` CREATE: `p_type_arg`, `p_type_args`, expression type arguments, `dyn_bound`, `static`, `p_type_start` | B01 | `mk` |
| B14 | code-1 | `src/syntax/parse_bin.c` CREATE: `p_expr`, `p_cond_expr`, `p_lor_level`, binary levels, bit chains (E108), non-associative comparison and `or` (E106), `or else` handler, assignment-in-expression check (E107) | B01 | `mk` |
| B15 | code-1 | `src/syntax/parse_unary.c` CREATE: `p_unary`, `p_postfix`: prefix ops, `as`, call, index, range index, `.ident`, `.int`, `?`, struct literal and `nostruct` (E105), `NF_PAREN` bookkeeping | B01 | `mk` |
| B16 | code-1 | `src/syntax/parse_primary.c` CREATE: `p_primary`: literals, ident, splice, `sizeof`/`alignof` (Q146), quantifier (Q151), `start`/`spawn`, dispatch to if/match/block/unsafe/scope/select/when/quote/closure/array/dyn; `list`/`map` used as a name in a dynamic file E113 | B01 | `mk` |
| B17 | code-1 | `src/syntax/parse_array.c` CREATE: `p_array_lit` (Q164 incl. `..`), `p_dyn_literal` | B01 | `mk` |
| B18 | code-1 | `src/syntax/parse_closure.c` CREATE: `p_paren`, `p_closure_ahead`, `p_closure_at`, params, `use [...]` captures, E111, E117 for rest params in closures | B01 | `mk` |
| B19 | code-1 | `src/syntax/parse_args.c` CREATE: `p_args` (list recovery point per argument, `SYNC_LIST`; parameter, field, arm and element lists use the same helper), `p_arg_term`, type-only lookahead (Q109), `[N]T` vs `[e]` | B01 | `mk` |
| B20 | code-1 | `src/syntax/parse_pat.c` CREATE: `p_pattern`, `p_binder`, field patterns, range patterns | B01 | `mk` |
| B21 | code-1 | `src/syntax/parse_select.c` CREATE: `p_select` | B01 | `mk` |
| B22 | code-1 | `src/syntax/parse_recover.c` CREATE: `p_rec_push/p_rec_pop`, `p_recover` (pops, sync sets SYNC_ITEM/SYNC_STMT/SYNC_LIST bounded by the bracket-partner table, builds `NK_ERROR`), `p_should_report` (cascade rule, `max_errors`, final note attached with `diag_note`); recovery points use the two-statement `setjmp` pattern of `parser_state.h` | B01 | `mk` |
| B30 | code-2 | `src/syntax/parse_stmt.c` CREATE: `p_stmt`: let/binders (block-level `const`/`var` are `NK_LET`), assignment (E107), expr stmt, return/break/continue/goto/label/asm/defer, local items including `test` items (Requirement 32), foreign-word errors (E113/E109) | B01 | `mk` |
| B31 | code-2 | `src/syntax/parse_block.c` CREATE: `p_block` (statement-level recovery point per statement, `SYNC_STMT`), tail rule (`NF_TAIL`, including a final `when`), `unsafe` and `scope [timeout]` blocks, `p_fn_body` | B01 | `mk` |
| B32 | code-2 | `src/syntax/parse_if.c` CREATE: `p_if`, `p_match`, arms, guards (closure ambiguity rule), `default` (Q121), expression arms | B01 | `mk` |
| B33 | code-2 | `src/syntax/parse_loop.c` CREATE: `p_while`, `p_for` (both forms), `p_decreases` | B01 | `mk` |
| B34 | code-2 | `src/syntax/parse_item.c` CREATE: `p_file` (item-level recovery point per item, `SYNC_ITEM`), `p_item`, `p_item_body`, item pragmas and the file pragma, imports and bare paths, const/var items (E116), `test` item with any expression as name (Requirement 32), item-level call and `when` | B01 | `mk` |
| B35 | code-2 | `src/syntax/parse_gen.c` CREATE: `p_generics`, `p_gparam`, `p_where`, `p_type_head` | B01 | `mk` |
| B36 | code-2 | `src/syntax/parse_decl.c` CREATE: struct/enum/union/alias, `where` (Q156), intrinsic `struct S;` (E116), enum `: T` underlying type and variant `= expr` values (Requirement 34) | B01 | `mk` |
| B37 | code-2 | `src/syntax/parse_fn.c` CREATE: `p_fn`, `p_params`, `diverges` (Q149; on `fn @` E114, Requirement 33), rest parameters (Q167, E117), `...`, `fn @` (E112/E116), extern block, export fn | B01 | `mk` |
| B38 | code-2 | `src/syntax/parse_contract.c` CREATE: `p_contracts`, `p_discharge`, test domains | B01 | `mk` |
| B39 | code-2 | `src/syntax/parse_req.c` CREATE: `p_requirement` (`diverges` on an operation E114, Requirement 33), `p_satisfy`, `p_satisfy_ahead`, `p_law` | B01 | `mk` |
| B50 | test | `tests/unit/test_parse_types.c` CREATE: every §2.5 form (via `--cat type`), `typeof(e)` and `typeof` as a plain type name, E111, E106, `NF_PAREN` | B12, B13 | `mk test-unit ONLY=test_parse_types` |
| B51 | test | `tests/unit/test_parse_expr.c` CREATE: the levels table of language.md §7.1, `as` binding, E106/E107/E108, range index and borrows (Q106, Q134), `?`, `or else`, struct literal and E105 | B14, B15 | `mk test-unit ONLY=test_parse_expr` |
| B52 | test | `tests/unit/test_parse_prim.c` CREATE: literals, `sizeof`/`alignof` (Q146), quantifiers (Q151) vs identifiers `exists`, array literals (Q164 all forms), tuple/closure/grouping (Q107, Q108), dyn literals (Q101) | B16, B17, B18 | `mk test-unit ONLY=test_parse_prim` |
| B53 | test | `tests/unit/test_parse_args.c` CREATE: Q109 neutral arguments, `[N]T` vs `[e]`, `_`, `&[]T`, fn types, expression type args | B19, B13 | `mk test-unit ONLY=test_parse_args` |
| B54 | test | `tests/unit/test_parse_pat.c` CREATE | B20 | `mk test-unit ONLY=test_parse_pat` |
| B55 | test | `tests/unit/test_parse_stmt.c` CREATE: statements, tail rule, labels, defer forms, for forms, decreases, asm/goto | B30–B33 | `mk test-unit ONLY=test_parse_stmt` |
| B56 | test | `tests/unit/test_parse_ct.c` CREATE: `when` chains and expression-position `else`, token-tree capture and E104, splices (E103 outside, nodes in `parse_tokens`), sequence splice positions (Q152), `eager_branches`, `select` | B11, B21, B32 | `mk test-unit ONLY=test_parse_ct` |
| B57 | test | `tests/unit/test_parse_item.c` CREATE: items, enum `: T` and `= e` (Q200), nested and string pragma arguments, pragmas and placement of the file pragma, imports and bare paths (Q157), E116 with and without `compiler_unit`, `where` (Q156), `diverges` (Q149, E114 on `fn @`), `test` items with a non-literal name and at statement level, rest parameters and E117, methods and type heads, extern/export | B34–B37 | `mk test-unit ONLY=test_parse_item` |
| B58 | test | `tests/unit/test_parse_req.c` CREATE: requirement, satisfy (generic, unsafe), laws, discharges, contracts, `satisfy(` call vs declaration | B38, B39 | `mk test-unit ONLY=test_parse_req` |
| B59 | test | `tests/unit/test_parse_ids.c` CREATE: over the spec examples (path from `argv`/env `SC_ROOT`): ids unique and dense, spans nested, `ast_visit` set equals id range, two parses give identical dumps, `parse_tokens` sets `org` | B10 | `mk test-unit ONLY=test_parse_ids` |
| B60 | test | run `tests/grammar/examples.sh` and `trunc.sh` over the examples and truncations, fix nothing; write the failures to the task report for the fix batch | all code | report written |
| B61 | test | `tests/unit/test_parse_recover.c` CREATE: N independent errors give N diagnostics in order (items, statements, argument lists), no cascade at one token, recovery never crosses an unbalanced bracket, `max_errors` cap and its note attached to the last diagnostic, a file with errors returns NULL, recovery in a loop over 200 errors (exercises the `volatile` rule) | B22, B30, B31, B34 | `mk test-unit ONLY=test_parse_recover` |
| B70 | review | read-only review of areas against grammar §2.1–§2.7 productions: checklist report | B50–B61 | report |
| B71 | review | read-only review against §2.8–§2.10 and §3 notes 1–12: checklist report | B50–B61 | report |

Batch widths: scaffold 2, code-1 13, code-2 10, test 12, review 2. Recommended pool: 6. Critical path: B01 → B10/B14/B15 (every area reaches `p_expr` and `p_primary`) → B30/B31 → B55; the `item`-side tasks (B34–B39) are independent of the statement side.

Inherently sequential: `parse_core.c` (B10) is the one file all others call; no task depends on its body, only on the header.

### Stage M1c: conformance suite. 36 tasks, pool 6

M1c tasks write only files under `tests/grammar/`, `tests/lex/` and `tests/qrows.d/m1.txt`. Its `[scaffold]` and `[code-1]` batches can run beside M1b (authoring only). Each task reads the relevant spec text and writes cases from it, then (after M1b) runs `scparse` over them and reports every disagreement as a finding. It does not change the parser. Findings go in the task result; the review task is the only editor of `compiler/docs/spec-issues.md`.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| C01 | scaffold | `tests/grammar/CASES.md` CREATE: how the M0 directives are used here (`expect` one line per diagnostic, `flags`, `dump: ast`, `q`, `xfail`, informational `grammar`), naming, golden regeneration (`sh tests/run.sh --update grammar`); `tests/grammar/lint_headers.sh` CREATE (every header key is an M0 directive or `grammar`, every `err_` has an `// expect:`, `sh -n`-clean) | M1a | `sh compiler/tests/grammar/lint_headers.sh` |
| C10 | code-1 | Q164 array literals: `ok_array_*.sc` (empty, nested, trailing `..`, `[..]`, multi-line, comma), `err_array_*.sc` (`..` not last, `[.. , 1]`) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C11 | code-1 | Q141 raw strings: `ok_raw_*.sc`, `tests/lex/ok_raw_*.sc` with `.tokens` goldens, E115 cases, `r` as identifier, `r#x` | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C12 | code-1 | Q146 `sizeof`/`alignof` as expressions, as identifier E113, with type args only (`sizeof(a + b)` E114) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C13 | code-1 | Q151 quantifiers: `exists`/`forall` binder forms, nesting, in parameter types of laws, as ordinary identifiers (`const exists = 1;` parses; M2 rejects it under Q86/E209) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C14 | code-1 | Q167 rest parameters: valid last position, E117 for not last, in run-time fn, requirement operation, closure, extern | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C15 | code-1 | Q156 `where` on struct/enum/union with generics, constraint forms `R(T)` and `T: R`, errors | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C16 | code-1 | Q149 `diverges`: fn, foreign, export (ok); `fn @` and requirement op (E114, Requirement 33); with/without contracts, `-> diverges` error | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C17 | code-1 | expression type arguments: `eq(u32, dbl(n) + 0, n + n)`, `xs[0]`, lifetimes, holes, `static`, `dyn` bounds | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C18 | code-1 | Q112/§1.4 contextual words as identifiers: one `ok_ctx_<word>.sc` per word (about 25, including `typeof`, `vec`, `mask` outside type position) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C19 | code-1 | reserved words: generated `err_reserved_<word>.sc` for each of the 39 words (E113, `switch` E109), generator script `tests/grammar/gen_reserved.sh` | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C20 | code-1 | E100–E103 `err_`: invalid character, non-ASCII, unterminated string/char/comment, bad escapes, E101 forms, E102 overflow, E103 forms, with column checks | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C21 | code-1 | E104–E110 `err_`: E104 in quote and untaken `when` (all bracket kinds), E105 (name, qualified, generic head), E106 (comparison, `or`, type `or`), E107, E108, E109, E110 (`#include`, `#define`, `#if`) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C22 | code-1 | E111–E117 `err_`: E111 forms, E112, E113 foreign words, E114 samples, E115, E116 (fn, `fn @`, struct, const; `ok_` with `// flags: --compiler-unit`), E117 | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C23 | code-1 | Q101 dynamic files (incl. `list`/`map` as a name E113), Q110 `when`/`quote` forms and `--eager`, Q113 splice, Q152 `$xs` token trees, `test` items with a non-literal name and inside a block (parse ok) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C24 | code-1 | Q153 columns: CRLF vs LF equal columns, tabs, multibyte UTF-8 in comment/string before an error, BOM first line (not counted), end-of-file errors | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C25 | code-1 | grammar §3 notes 1–6 (`ok_dis_*.sc` with `// dump: ast` headers, `err_dis_*.sc`; the `.ast` goldens are generated in C50): struct literal vs block, bit chains, range borrows, closure/tuple/grouping, array literal/type, neutral args | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C27 | code-1 | recovery cases (Requirement 30): `err_recover_*.sc` with two to five independent errors each (items, statements, argument and field lists, unbalanced brackets, error at end of file, `max_errors` with `// flags:`) and one `// expect:` line per diagnostic | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C26 | code-1 | grammar §3 notes 7–12, plus Q120 (`const` pointee), Q121 (`default`), Q126 (`or else`), Q134 (`as` precedence), Q125 (`select`) | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C40 | code-2 | port `err_a*` … `err_c*` of the prototype (23 files): copy, add `col`, run, report differences (extra diagnostics from recovery: a genuine second error gets its own `// expect:`, a cascade is reported as a parser bug) | M1b, C01 | `sh compiler/tests/run.sh grammar` |
| C41 | code-2 | port `err_d*` … `err_o*` (25 files) | M1b, C01 | same |
| C42 | code-2 | port `err_p*` … `err_w*` (29 files) | M1b, C01 | same |
| C43 | code-2 | port the 15 `ok_*`: rewrite the retired forms (`ok_items.sc:60`), regenerate the 10 `.dump` into `.ast`, review each against the old dump | M1b, C01 | same |
| C44 | code-2 | convert `unsup_[a-e]*` (27) to `ok_` + `.ast`, review each golden against its source | M1b, C01 | same |
| C45 | code-2 | convert `unsup_[f-o]*` (28) | M1b, C01 | same |
| C46 | code-2 | convert `unsup_[p-s]*` (29) | M1b, C01 | same |
| C49 | code-2 | convert `unsup_[t-z]*` (20) | M1b, C01 | same |
| C50 | code-2 | generate and review the `.ast` goldens of C25's `ok_dis_*` cases | M1b, C25 | same |
| C47 | code-2 | examples: golden `.ast` for the 6 spec examples under `tests/grammar/examples/`, the run over all 45 files; list every failure with line | M1b, C01 | `sh compiler/tests/grammar/examples.sh` |
| C48 | code-2 | `tests/grammar/gen_big.sh` CREATE and the linear-time check of requirement 29 (50,000 generated lines, 2 s budget) | M1b, C01 | script exits 0 |
| C28 | code-1 | Q199/Q200/Q202/Q204/Q205 syntax (Requirement 34): `ok_typeof_*.sc` (in params, fields, results, `typeof(^x)`, nested in `ref(a, typeof(e))`), `ok_enum_repr_*.sc` (`: u8`, `: c_int`, alias, `= e` with constants and negative values, payload enum with `: T`), `ok_vec_type.sc` (`vec(f32, 8)`, `mask(8)`), `ok_const_arith_targ.sc` (`T(a, U, R - 1)`), `ok_pragma_attr_*.sc` (`fp(contract)`, `fp(reassoc)`, `no_restrict`, `target_features("avx2")`, `inline`, `section(".data")`), `ok_reserved_names_parse.sc` (reserved names parse as identifiers; M2 rejects them), each with `// dump: ast` and `// q:` tags | C01 | `sh compiler/tests/grammar/lint_headers.sh` |
| C60 | test | `tests/qrows.d/m1.txt` CREATE (the only M1 waiver task: `Qn due M1` for each row of Requirement 27 that M1 owns—not Q199/Q200/Q202/Q204/Q205, which stay due M3/M5/M6—and `Qn due Mk` with a reason for the rest) and `tests/grammar/check_codes.sh` CREATE (every code E100–E117 appears in an `// expect:` line; no header key outside M0's directives and `grammar`); run qcheck for M1's rows | C10–C50 | `sh compiler/tests/grammar/check_codes.sh && make -C compiler qcheck STRICT=1 DUE=M1` |
| C61 | test | clean build and full test under `CC=clang` and `CC=gcc`: `mk clean && mk test` both; report sanitizer findings | C40–C50 | `mk clean && mk test && mk clean && make -C compiler CC=clang test` |
| C62 | test | count check against the prototype: at least 77 `err_`, 15 + 104 `ok_` cases present; golden count equals ok-with-ast count | C40–C50 | script exits 0 |
| C70 | review | read-only: collect findings of C10–C48 into `docs/spec-issues.md` (the only editor), decide for each differing prototype case whether test or parser is wrong, list every `// xfail:` case as a fix task for the orchestrator's fix batch; also record the decided readings R1-D6 (BOM, stray `$`), R1-D7 (`diverges` on requirement operations) and the escape disagreement (§5 vs grammar §1 `\'`, `\xHH` above 0x7f in a char) | C60–C62 | report |
| C71 | review | read-only: walk Requirements 1–34 against the test list; report any requirement with no test | C60–C62 | report |

Batch widths: scaffold 1, code-1 19, code-2 11, test 3, review 2. Recommended pool 6. Critical path: M1b merge → C40/C44 → C61 → C70.

### Whole milestone

Total 109 tasks in three stages (34 + 39 + 36), widest batch 19 tasks (M1c code-1), most batches 9–14. Critical path of the milestone: `ast.h` (A03) → AST core and lexer (A14, A16, A11) → parse stage (A31) → parser state header (B01) → expression core (B10, B14, B15, B16) → statement and item tasks (B30–B39) → parser tests (B50–B59) → port and triage (C40–C48) → full test (C61) → review (C70). Fix batches follow each review and are not planned here.

Fallback if the pool is small: M1b code tasks have no dependencies on each other, so they can be run in any order; ship the stage when every `test_parse_*` passes.

## Open questions (for `compiler/docs/spec-issues.md`)

1. `exists`/`forall` "immediately followed by `(`" (grammar §1, language.md §1.4, Q151): does a space or comment in between (`exists (x: T, p)`) count? Implemented as the next token, with `TF_SPACE_BEFORE` available if the answer is "adjacent only".
2. Type after `as` (grammar §2.8 `cast_level = prefix_level { "as" type }`, `type` includes `T or E`): `x as i32 or y` is then ambiguous with the level-11 fallback. Implemented as in the prototype (G4 notes): the target excludes `T or E`; a result type needs parentheses.
3. `bare_path` against `expr` in `import_path` (grammar §2.1): `include(a.b)` and `include(a-b)` read either way. Implemented as the prototype: a path with at least one `/` or `.` is a bare path; a lone name, or `a-b`, is an expression.
4. `lifetime` after `ident :` (grammar §2.2, §2.3): a parameter `x: lifetime` could be a value parameter whose type is a user type named `lifetime`. Implemented: it is always the kind. Is `lifetime` reserved as a type name (Q86)?
5. Match guard against closure: `x if (c) => { ... }` reads `(c) =>` as a closure parameter list per grammar §3 note 4. Implemented as the prototype: inside a guard, a group followed by `=>` ends the guard. Not stated in grammar.md.
6. Block-bodied final form (`{ ...; if c { a } else { b } }`, language.md §8.2): statement or tail value? Implemented as the tail with `NF_TAIL`.
7. (Resolved by the user: the parser recovers and reports every syntax error, Requirement 30.)
8. `r#foo` (no closing quote): Q141 says the lexer starts a raw string at `r` followed by `#`, so the result is E115 rather than E110/E100. Confirm.
9. A BOM at the start of a file: do columns on line 1 count its three bytes? Decided by the user (R1-D6): no; the BOM is not part of the registered text. Recorded in spec-issues (the spec does not say).
10. Code for invalid UTF-8 (anywhere, including comments, strings and raw strings, §1.1 and Q141) and for a non-ASCII byte outside literals and comments: E100 assumed ("a character outside the source alphabet"). Also a stray `$`: E103 kept (decided R1-D6) although §15.2 words E103 as "outside a quote". And escapes: language.md §5 omits `\'`, which grammar §1 lists (grammar followed); `\xHH` above 0x7f in a character literal is undefined (rejected as E100).
11. E117 in a closure: the grammar has no rest form in `closure_param`, so a closure `x: ...C` is also not an E114 case; language.md §3.1 names a closure in the E117 list. E117 implemented.
12. `const x;` (no type, no initializer) and `const X: T;` in a compiler-provided unit: the grammar allows both shapes of `const_item`; only the intrinsic form `const NAME: T;` is legal and only in a compiler-provided unit (E116). The untyped `const X;` is accepted syntactically and left to M3 (the prototype's checker rejected it).
13. `pub extern "C" fn` ABI string and `extern "libc"`: the grammar says the string is `"C"`; the parser keeps any string and leaves E-code policy to M2 (the prototype accepted other strings, G9 notes).
14. `diverges` on a `fn @` and on a requirement operation: E114 (decided R1-D7); Q149 says requirement operations may not diverge but gives no code. `when` in expression position requires `else` (language.md §3.4): reported by the parser as E114; the grammar's `when_form` makes `else` optional everywhere, so a grammar-only reader would accept it.
15. Integer literal larger than `u64`: not a lexical error here (`NF_OVERFLOW`, M3 reports under Q83). Confirm there is no E1xx code for it.
16. `include`/`cinclude` as ordinary calls inside expressions versus `import` items: only the item-level form `include(...);` becomes `NK_IMPORT`; a call elsewhere is an `NK_CALL`. Confirm that is the intended grammar reading (`import` is an item production only).
17. The compiler-provided-unit list for E116 is `spec/modules-and-tooling.md` §5; the parser takes it as `ParseOpts.compiler_unit` from the driver (M2). Confirm that M2, not the parser, decides by path.
