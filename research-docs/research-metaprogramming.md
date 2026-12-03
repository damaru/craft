# Research output: metaprogramming systems (verbatim)

Query (deep research, 6 sub-queries): Compare metaprogramming systems: C preprocessor, Rust macro_rules and procedural macros, Lisp and Scheme syntax-rules hygiene, Nim templates and macros, Zig comptime, D string and token mixins, Jai compile-time execution, Terra. Focus on hygiene, typing of macro arguments, staging and compile-time execution, error reporting, and tooling.

Sub-queries:
- Rust macro_rules hygiene and limitations compared with procedural macros token streams
- Zig comptime design: types as values, compile-time evaluation, no macros
- Nim macros typed templates versus untyped AST macros
- Scheme syntax-rules hygiene and Racket syntax objects
- D language string mixins and compile-time function execution versus C preprocessor
- C preprocessor problems: token pasting, multiple evaluation, no type checking, debugging

Note for readers: this file is the researcher's output copied as returned. Its citations were not all verified. The survey in `metaprogramming-survey.md` states which claims are weaker, in particular the Jai material and several forum and blog sources.

---

Metaprogramming systems differ mainly in *when* code is generated, *what* the generator sees (text, tokens, syntax trees, or typed values), and *how* hygiene and errors are handled. The C preprocessor works on text before parsing[109][110]. Rust splits into declarative `macro_rules!` and procedural macros that consume token streams[49]. Scheme's `syntax-rules` is hygienic by default[91]. Nim offers typed and untyped templates and AST-level macros[13][76]. Zig removes macros entirely and runs ordinary code at compile time[18][60]. D offers string and template mixins alongside CTFE[109][111]. Jai and Terra are the most recent designs covered here, and the sources on both are thinner, so their claims are reported with that caveat.

## Comparison at a Glance

| System | Unit of generation | Hygiene | Argument typing | Compile-time execution | Error model |
|---|---|---|---|---|---|
| C preprocessor | Text / tokens[41][38] | None; no scope awareness[44][110] | None; no type checking[42] | Textual expansion only, before semantic analysis[42] | Errors point at expanded code[150][152] |
| Rust `macro_rules!` | Token trees with typed fragments[5] | Mixed-site for locals, labels, `$crate`; items not hygienic[45][46] | Fragment specifiers (`expr`, `ty`, `ident`, `tt`)[5][45] | Expansion at compile time; no general evaluation[45] | Rule-by-rule matching; confusing errors reported[5][45] |
| Rust proc macros | `TokenStream` to `TokenStream`[49] | Set per token by `Span` (call-site, mixed-site, def-site)[2][48] | Untyped token streams; parsed via `syn`[53] | Arbitrary Rust runs in the macro crate[49][52] | `compile_error!`-style tokens attached to spans[4][3] |
| Scheme `syntax-rules` | Hygienic rewrite rules[7][91] | Automatic[91] | Pattern matching on syntax[7] | Expansion-time transformers[91] | Hard to produce good errors; no guarded patterns[12] |
| Nim templates / macros | AST (`NimNode`)[13][81] | Templates hygienic by default; `dirty` removes it[76][13] | `typed` vs `untyped` parameters[76][77] | Macros run at compile time on AST[13] | Macro output is re-checked by the compiler[77] |
| Zig `comptime` | Ordinary Zig values and functions[61][62] | Not applicable; no macros[60][73] | Comptime-known parameters, specialized per value[60][61] | Interpreter with a backward-branch quota[59][63][69] | Compile-time errors such as "unable to evaluate constant expression"[61] |
| D string / template mixins | Strings parsed as code (string) or template instances (template)[109][124] | Mixins follow normal scoping rules[109][110]; template mixins paste into the enclosing scope[124] | Mixed-in code goes through semantic analysis[109] | CTFE on pure functions[111][112] | Debugging generated code is hard[117][118] |
| Jai `#run` / `#insert` | Full AST, read-write during compilation[25] | Not covered in the sources | Not covered in the sources | Any function tagged `#run`[25] | Not covered in the sources |
| Terra | Lua-generated Terra code via quotes and escapes[32] | Unique names via `symbol`; shared lexical scope[32][36] | Typechecked after specialization[37] | Lua runs at compile time; Terra specialized eagerly[33][36] | Pretty-printed specialized output (`:printpretty`)[32] |

## Hygiene

### The C preprocessor: no hygiene at all

The C preprocessor performs pure textual substitution without type checking or scope[41]. Its macros cut across all scopes and are not coding-hygienic[109][110]. The result is that a macro can capture or shadow names it did not intend to touch. The GNU documentation's own pitfalls section lists misnesting, operator precedence, and side-effect duplication as counter-intuitive consequences of the rules[143]. Parenthesization and `do { } while (0)` wrapping are the usual defenses[144][145][147].

Token pasting adds another hazard. The `##` operator is "effectively a blind juxtaposing operator" that may form an invalid token[130]. Examples include `x->type##_value()`, which GCC rejects with "pasting formed '->a', an invalid preprocessing token"[131]. Pasting is a programmer error under the C standard, and the result is undefined behavior[40][43].

### Rust: mixed-site hygiene for `macro_rules!`

`macro_rules!` macros have mixed-site hygiene. Loop labels, block labels and local variables are looked up at the definition site, while other symbols resolve at the invocation site[45]. Hygiene works by attaching an invisible syntax context to identifiers; a `let a` written inside the macro is a different `a` from one the caller supplies[46]. Items such as functions and types are not hygienic under `macro_rules!`, which is why `$crate` exists for reaching helper items from the defining crate[46][45].

Procedural macros are described in the Reference as unhygienic, behaving as though their output were written inline at the call site[1][49]. The finer model lives in `Span`. `Span::call_site()` resolves as if written at the invocation, `Span::mixed_site()` gives `macro_rules!`-like hygiene, and `Span::def_site()` is the unstable, truly hygienic option[2][47][48]. The `proc-macro2` documentation says generated identifiers with a call-site span are visible at the call site, and hygiene is controlled per identifier by choosing spans[51]. One blog argues that hygiene works the same for both macro kinds because it depends only on the syntax context carried by the output AST[50]. The two positions are reconcilable: the span determines hygiene, and the macro kind does not.

### Scheme and Lisp: syntactic hygiene and its successors

Kohlbecker introduced hygienic macro expansion in 1986; syntactic closures (Bawden and Rees, 1988), explicit renaming (Clinger and Rees, 1991) and syntax-case (Dybvig, 1992/1993) followed[8][11][91]. Hygiene in this family "prevents accidental capture so programmers need not track all lexical scopes mentally"[8]. `syntax-rules` and explicit-renaming macros are hygienic, while syntactic closures have no universally accepted design[10]. Syntactic closures and explicit renaming are lower-level and leave hygiene to the macro writer, whereas `syntax-rules` and `syntax-case` enforce it automatically by default[91].

The Dybvig algorithm tags each macro use with a fresh mark, transforms the input, reapplies the mark so that marks on the original input cancel, and recurses[96]. Racket's expander replaces renaming with scope sets: every identifier carries a set of scopes, and a reference binds to the entry whose scope set is a subset of its own[88][89]. Racket's own docs describe `datum->syntax` as the escape hatch that gives a datum a chosen lexical context[98][99]. Flatt's JFP paper notes that the older mark-and-rename model left it "hardly apparent" whether macros respected lexical scope as intended[95].

Hygiene in the strong sense has known limits. The HOPL survey includes a section titled "Strong Hygiene Found to be Not So Strong After All" covering the Petrofsky extraction and Kiselyov defilement[93]. The Racket scope-set paper also notes that a renaming-based specification "becomes unwieldy for recursive definition contexts"[88].

### Nim: hygienic templates, opt-out with `dirty`

Templates are hygienic by default and open a new scope. Symbols declared inside are gensym'd (types, vars, lets, consts) or inject'd (procs, iterators, templates, macros, and any name passed as a parameter)[76][13]. The `inject` and `gensym` pragmas only work inside template definitions[76]. The `dirty` pragma removes hygiene entirely, and `inject` and `gensym` have no effect inside dirty templates[13]. Nim's macros are not hygienic by default in the same way; the manual explains that symbols default to gensym or inject according to kind[13].

### Zig: no macros, so no macro hygiene

Zig has no macro system[71][73]. Its documentation states that `comptime` "replaces the C preprocessor and macro machinery"[18]. Matklad's analysis explains the deliberate omission of "dynamic source code generation by injecting arbitrary strings or token trees"[60]. Hygiene questions therefore do not arise in the macro sense, because generated code is ordinary Zig code that is specialized rather than spliced.

### D: string mixins versus template mixins

String mixins are "compiled as regular D code"[109], and D's article claims they follow normal scoping rules and are hygienic, unlike C macros[109]. The official D article makes the same contrast: C macros have no scope and are unknown to the debugger, whereas D has no preprocessor at all[110]. Template mixins are different: `mixin template Abcd(T) { T a, b, c, d; }` pastes code into the surrounding scope[124], which is copy-paste rather than hygienic substitution.

### Jai and Terra

For Jai, the sources describe `#insert` and full AST access during compilation[25] but give no hygiene model. Any claim about Jai hygiene would be unsupported by these sources.

Terra's staging provides hygiene through `symbol`s. Symbols "create unique names at compile time"[32]. Terra combines staging, a shared lexical environment and hygiene[36]. Escapes `[ lua_exp ]` splice Lua results into Terra code, and quotes generate Terra fragments[32].

## Typing of Macro Arguments

### C: no argument typing

Because the preprocessor runs before semantic analysis, macros "do not undergo type checking and will accept any input"[42]. Function-like macros are generic across types but require caution with side effects[42]. Double evaluation is the classic trap: `min(x + y, foo(z))` may call `foo` twice[133][134]. Inline functions, by contrast, get type checking and avoid double evaluation[150][137]. The CERT rule PRE00-C recommends `inline` or `static` functions where call-by-name semantics are not needed[139].

### Rust: fragment specifiers and their limits

`macro_rules!` matches typed fragments such as `ident`, `expr`, `ty`, `tt`, `path`. Fragments are parsed rather than textually substituted, and once captured they are opaque to later matching[5][45]. The follow-set rules restrict what may follow each fragment (e.g. `expr` may only be followed by `=>`, `,` or `;`)[45]. RFC 550 explains the reason: an unambiguous matcher can become ambiguous when fragment syntax changes, and the parser bails out with a "local ambiguity" error rather than choosing[55].

The escape hatch is `tt`. Overly generic `$($tt:tt)*` matching "loses type-directed errors"[5], and RFC 550 notes that raw `tt` "forces hand-written validation" while `expr`, `ty` and `pat` fragments give targeted errors such as "expected expression"[55]. Token munchers reach ergonomic limits quickly[54].

Procedural macros work on token streams instead. Compared with `macro_rules!`, they "process token streams using Rust code instead of just pattern matching"[52]. The Reference notes they are functions from `TokenStream` to `TokenStream`, a more stable interface than AST nodes[49]. The sources do not describe proc macros as having access to type information; they operate on tokens, and `syn` is used to parse them into syntax trees[53][57].

### Scheme: pattern matching on syntax

`syntax-rules` "is strictly less powerful than syntax-case" because it automatically adds syntax-quote to templates and has no guarded patterns, which makes good error messages harder[12]. `syntax-case` is "intended to address limitations of syntax-rules"[94].

### Nim: typed versus untyped parameters

Nim's distinction is the most explicit in this group. An `untyped` parameter means symbol lookup and type resolution are not performed before the expression is passed to the template, so undeclared identifiers can be passed[76][78]. A `typed` parameter is checked first; the template example `declareInt(x: typed)` with `x = 3` is invalid because `x` has no declared type yet[76]. Untyped macro arguments are passed before semantic checking, so the tree "only needs to be parsable"[77]. Typed arguments are checked first, with identifiers resolved to symbols and implicit conversions visible as calls[77][83].

Nim's trade-off is that "untyped arguments do not play well with overload resolution"[77]. Overloads must also agree on the positions of untyped parameters[86]. One RFC discussion calls untyped parameters an "anti-feature" to phase out, while others reply that essentially all DSLs need some untyped input[85]. A template also "cannot look inside an untyped parameter"; macros can parse it and act conditionally[80].

### Zig: specialization and typed values

Zig's comptime parameters are typed values known at compile time, and generics arrive as "compile-time duck typing" that works mostly like C++ template parameters[61]. Passing a value that is not compile-time known to a `comptime` parameter is an error, such as "unable to evaluate constant expression" when passing `if (condition) f32 else u64`[61]. Matklad notes the restriction: `f(92, user_input())` is fine but `f(user_input(), 92)` is not[60]. Mihalis Tsoukalos claims comptime code "operates on actual Zig types and values so type errors are caught by the compiler immediately"[20], which is a secondary claim.

### D: mixins are typed only after they are generated

A string mixin's output "must form complete declarations, statements, or expressions" and is parsed and compiled as D code[110][109]. Since mixins occur during semantic analysis, they do not affect lexing or parsing[110]. A forum proposal notes the compiler does not verify a mixin string after compilation, and asks that it do so[127]. D's own commentators warn that D "can generate invalid code if misused"[119].

### Terra: typechecking after specialization

Terra is a "staged, low-level, C-like systems language embedded in dynamically typed Lua"[35]. Staged programming has two phases: untyped Terra expressions are constructed and stitched together, then specialized, then typechecked[35]. "Terra code is typechecked after specialization, so Lua-generated code gets Terra typing"[37].

### Jai

The sources describe Jai's metaprogramming as strings and AST manipulation with `#insert`[28], but they do not describe its argument typing.

## Staging and Compile-Time Execution

### C preprocessor

The preprocessor runs before lexing in C[109][110]. It is not a compile-time language in any general sense: it has "no type system, no scope, no debugger integration"[44]. The ordering is significant because the preprocessor must check for accidental pasting "before and after each macro replacement"[38].

### Rust

Macro expansion is a separate phase from evaluation. Rust's constant evaluation is described as "comparatively limited"[17]. The Reference's expansion model tries each rule in turn and transcribes the first match; if that expansion errors, later rules are not tried[45].

### Scheme and Racket

Scheme's transformers run at expansion time. In Racket, Flatt's syntax objects combine a piece of program with its lexical context, and `datum->syntax` converts data into syntax objects with a given context[98][100]. Racket's macro API "exposes compile-time binding and sub-expression expansion"; phase shifting handles pattern variables in compile-time positions[95]. The sources do not describe Scheme's staging beyond this.

### Nim

Macros "run at compile time, take AST as input, and return transformed AST"[13]. Semantic analysis happens at least twice: resolve the invocation, execute the macro body, replace the invocation AST, then re-run semantic analysis on that region[13]. The style guide recommends the least powerful construct: "proc/iterator, then generic, then template, then macro"[13]. A macro "can change expression semantics", so the Nim tutorial advises using them "as little as possible but as much as necessary"[77].

### Zig

Zig's comptime is an interpreter with an evaluation budget. A backward-branch quota of 1000 applies by default, and `@setEvalBranchQuota` raises it[59][63]. The quota exists "to guard against accidental infinite loops"[63]. Eval branch quotas are per-declaration, a deliberate choice for concurrent analysis and incremental compilation[66]. One Hacker News thread says that as of Zig 0.16, comptime is "an interpreter with very limited optimization," so naive use can grind compilation[69]. A value, function call, or block marked `comptime` is fully evaluated before the binary exists[62].

Zig specialization is partial evaluation: marking a parameter `comptime` lets the compiler "partially evaluate f per value of x"[60]. Andrew Kelley describes this as keeping compile-time-known expressions central to keep the language small[61]. `comptime for` evaluates the whole loop at compile time, while `inline for` requires only that the length be known[60].

Matklad's post also lists a fundamental limit. Comptime has "no host leakage": a comptime program that prints the bytes of a `usize` gives different output for x86 and thumbeb, because Zig does not give comptime access to host architecture[60]. The same post notes that Rust declarative macros and `const fn` do not observe host architecture, but procedural macros do[60].

### D

D's CTFE evaluates functions at compile time in contexts including `enum` initializers, `static if`, `static foreach`, `static assert` and mixin arguments[111]. CTFE "semantics cannot depend on run-time values"[111]. Functions qualify for CTFE when all arguments are available at compile time and the function is pure[112]. The D spec warns that CTFE "can take considerably longer than run-time execution" and an infinite loop may hang the compiler[111]. The CTFE engine was rewritten: the old engine was "immediate-mode," and the new one replaced it with a retained design[113].

The `__ctfe` pseudo-variable evaluates to true at compile time. A forum caveat says `static if (__ctfe)` does not work, though `if (__ctfe)` does[115]. The forum also notes `__ctfe` can deliberately make results differ between compile time and run time[116]. D mixins generate code at compile time through CTFE: `mixin(expr)` evaluates `expr` to a string, which is then parsed and compiled as D code[109][22]. `ctRegex` uses both string mixins and CTFE to generate an optimized regex automaton during compilation[22].

### Jai

Jai's design, as described in these sources, runs code at compile time through `#run`[25]. During compilation, code "has full read-write access to the program's AST, so the build system, code generation, and data baking are all ordinary Jai code with no separate macro language"[25]. A "default metaprogram" of about 500-600 lines is loaded first and can be replaced, and the compiler runs a "compiler message loop" that delivers phase messages to the metaprogram[26]. A plain `#run` statement also executes at compile time without a metaprogram[27]. The sources describe these features as claimed by commentators, and the language was not yet publicly released when they were written[25].

### Terra

Terra's top-level code runs as normal Lua at compile time, and Lua code generates Terra code[33]. Specialization "happens eagerly at definition time"[36]. Terra functions are statically typed and executed at runtime, while the surrounding Lua code runs at compile (generation) time[34]. Terra itself has no macro language: "conditional compilation, namespaces, and templating are handled by the Lua meta-program rather than special constructs"[31]. Terra's "macros can be called like function calls but are evaluated at compile time"[32].

## Error Reporting

### C preprocessor

Errors in macro-expanded code appear at the expansion, not the source. GCC and Clang add "in expansion of macro" notes that connect the error line to the macro definition[152]. Debugging advice is to expand the macro with `gcc -E` and read the result[152][153]. The `-dD` option keeps `#define` directives, and line markers show which header introduced an expansion[156]. `__LINE__` inside a macro expands to the line where the macro is invoked, enabling diagnostic wrappers such as `LOG_ERROR`[154][155]. Commonly, errors "only appear after unexpected expansion and don't match the source"[156].

### Rust

Proc-macro authors usually report errors with `panic!`, which works but is "not elegant"; the alternative is to emit `compile_error!`-style tokens built with `quote`, so errors attach to spans of the input tokens[4]. Spans carry source location for diagnostics[2][3]. `macro_rules!` error reporting is weaker: users report "confusing macro error" messages when `ident`, `ty` and `path` look alike but differ in grammar[5]. A failed expansion does not fall through to later rules[45].

### Scheme

`syntax-rules` has no guarded patterns, so good error messages for incorrect syntax are harder to produce[12]. Racket's syntax objects preserve source information across expansion, and its debugging literature covers macro debugging[106].

### Nim

Nim's macro results "are always checked by the compiler, so apart from odd error messages nothing bad can happen"[77]. The tutorial notes the error messages can be odd[77]. Templates "cannot check that the user did not pass a function where a type is expected"; macros can[80].

### Zig

Zig's compile-time errors include "evaluation exceeded 1000 backwards branches ... use @setEvalBranchQuota() to raise the branch limit"[59]. The builtin `@compileLog` outputs values during compilation for tracing[18]. Invalid comptime calls produce errors at the callsite[61].

### D

Debugging string mixins is difficult. A forum commenter notes "essentially no ability to properly debug code generated by string mixins"[117]. The recommended technique is to change `mixin(x)` to `pragma(msg, x);` so the compiler prints the generated string[118][124].

### Terra

Terra's `:printpretty` shows the specialized output, which makes the generated code inspectable[32].

### Jai

The sources do not describe Jai's error reporting.

## Tooling

- **C:** `gcc -E` and `cpp` serve as the closest thing to a macro expander; Scott Vokes calls this "the closest thing C has to Common Lisp's macroexpand-1"[146]. Keeping macros in their own headers is recommended[146].
- **Rust:** Procedural macros require a separate crate with `proc-macro = true`[49]. `quote` and `syn` are the standard parsing and output tools[53]. `macro_rules!` is usable anywhere in the same crate, while proc macros can work on existing struct, enum and fn declarations[52].
- **Racket:** Flatt's "Let's Build a Hygienic Macro Expander" and related material are the recommended learning path for scope sets[90][100]. The `syntax/datum` library provides template support for building syntax[103].
- **Nim:** `dumpAstGen` prints the parsed AST at compile time; `treeRepr` and `getAst` assist in drafting macros[81]. Fusion's `buildAst` is a DSL for building `NimNode` trees[81].
- **Zig:** Matklad notes that comptime code trades tooling for language simplicity: "some tooling trade-offs such as weaker autocomplete" are reported when moving from X-macros[70].
- **D:** `pragma(msg, ...)` prints generated code during compilation[124][118]. Compile-time sequences can be iterated with `foreach`[123].
- **Jai:** The build system is ordinary Jai code, and the integrated build removes the need for CMake, according to a Hacker News commenter[30][25]. Commenters report full builds under three seconds for Blow's game[30]; these figures are unverified.
- **Terra:** `:printpretty` is the main inspection tool[32]. Metaprogram logic is plain Lua[33].

## Discussion and Trade-Offs

The systems fall into three philosophies. The first is **substitution with hygiene** (Scheme, Nim templates, Rust `macro_rules!`), where the generator is a pattern with bindings and the compiler manages scope. The second is **compile-time evaluation without macros** (Zig, D CTFE, Jai), where ordinary code runs during compilation. The third is **staged metaprogramming in a host language** (Terra over Lua, Nim macros over the AST API). Zig explicitly rejects string and token generation to preserve analyzability[60], while D's string mixins accept arbitrary strings and pay for it in debuggability[117][119]. Nim's `untyped` parameters buy DSL flexibility at the cost of overload resolution[77].

Hygiene is the clearest dividing line. The C preprocessor offers none, and nearly every other system in this comparison provides some form of it, by syntax context (Rust), scope sets or marks (Scheme), gensym/inject (Nim), or by not generating text at all (Zig)[8][45][76][60]. Argument typing shows the opposite trade: systems that match raw tokens or text lose type-directed errors, while typed or post-specialization systems keep them[5][42][37].

## Conclusion and Key Takeaways

- **Hygiene:** C has none; Rust offers `Span`-controlled hygiene; Scheme and Racket offer the strongest automatic model; Nim templates are hygienic unless `dirty`; Zig avoids the problem by not generating text[41][91][76][60].
- **Argument typing:** Nim's `typed` versus `untyped` split and Rust's fragment specifiers are the most explicit, while Terra and Zig type generated code after specialization[76][5][37][61].
- **Staging:** Nim and Rust macros run before semantic analysis of the expanded code; Zig and D run general code at compile time, with budgets and purity rules[13][59][111].
- **Errors:** Rust's `compile_error!` with spans and Zig's compile-time diagnostics give the cleanest messages in this set; C's are the weakest[4][59][42].
- **Tooling:** C and D rely on expansion output and `pragma(msg)`-style debugging; Nim and Terra provide AST and specialized-output inspection; Jai's integrated build is the most ambitious but least verified here[124][81][32][30].
- **Caveats:** Jai and Terra are covered mainly by secondary commentary and a language still in development; several claims about Jai are explicitly described as commentators' claims[25]. Claims about Racket and Scheme hygiene come from papers and surveys rather than implementation tests.

---

## Sources

[1] [Procedural Macros - The Rust Reference](https://doc.rust-lang.org/reference/procedural-macros.html)
[2] [Hygiene and Spans - The Little Book of Rust Macros](https://lukaswirth.dev/tlborm/proc-macros/hygiene.html)
[3] [Macros in Rust pt4 (Nick Cameron)](https://www.ncameron.org/blog/macros-in-rust-pt4/)
[4] [How to report errors in a procedural macro using the quote macro (Stack Overflow)](https://stackoverflow.com/questions/54392702/how-to-report-errors-in-a-procedural-macro-using-the-quote-macro)
[5] [Rust macro_rules fragment specifiers (tlborm)](https://lukaswirth.dev/tlborm/decl-macros/minutiae/identifiers.html)
[6] [Would this syntax be possible with macro_rules? (users.rust-lang.org)](https://users.rust-lang.org/t/would-this-syntax-be-possible-with-macro-rules/25553)
[7] [Scheme - Macros (R4RS appendix)](https://www.cs.cmu.edu/Groups/AI/html/r4rs/r4rs_12.html)
[8] [Chicken-users: macro systems and hygiene timeline](https://lists.gnu.org/archive/html/chicken-users/2008-04/msg00013.html)
[9] [Clinger, Hygienic macro expansion with syntactic environments](https://xivilization.net/~marek/tex/hellprog/papers/p155-clinger.pdf)
[10] [SRFI 211: Scheme Macro Libraries](https://srfi.schemers.org/srfi-211/srfi-211.html)
[11] [The Macrological Fascicle: Other macro systems - R7RS](https://r7rs.org/large/fascicles/macro/1/other-macro-systems.html)
[12] [Hygienic macros - The Adventures of a Pythonista in Schemeland](http://www.phyast.pitt.edu/~micheles/scheme/scheme28.html)
[13] [Nim Manual: Macros, Templates](https://nim-lang.github.io/Nim/manual.html)
[16] [Nim Tutorial (Part III) - Untyped arguments](https://nim-lang.org/docs/tut3.html)
[17] [Zig comptime: Things Zig comptime won't do (matklad)](https://matklad.github.io/2025/04/19/things-zig-comptime-wont-do.html)
[18] [Zig Compile-Time Metaprogramming (sagecode.org)](https://sagecode.org/roadmap/zig/comptime)
[20] [Zig comptime · Mihalis Tsoukalos](https://www.mtsoukalos.eu/2025/06/zig-comptime)
[22] [D Language Tour: String Mixins and CTFE](https://tour.dlang.org/tour/en/gems/string-mixins)
[23] [Template Mixins in D (rangakrish.com)](https://www.rangakrish.com/index.php/2022/01/23/template-mixins-in-d-programming-language/)
[25] [Jai in 2026: The State of Jonathan Blow's Programming Language](https://www.mrphilgames.com/blog/jai-in-2026)
[26] [How Jai Runs Code at Compile Time](https://www.youtube.com/watch?v=pBoZaO-fEmo)
[27] [Jonathan Blow on Jai Release Plans and Compile-Time Code Rewriting](https://www.youtube.com/watch?v=0nwZ2jdFrMg)
[28] [Jai Community Library Wiki - Overview](https://github-wiki-see.page/m/Jai-Community/Jai-Community-Library/wiki/Overview)
[30] [Hacker News: What features in Jai make it superior to C++ for games](https://news.ycombinator.com/item?id=46315517)
[31] [Terra (terralang.org)](https://terralang.org/)
[32] [GitHub - terralang/terra README](https://github.com/terralang/terra)
[33] [Terra: A Unique, Lesser-Known Systems Programming Language Built Inside Lua](https://levelup.gitconnected.com/terra-a-unique-lesser-known-systems-programming-language-built-inside-lua-d7cabbd832ea)
[34] [Terra: Low-level system programming language meta-programmed in Lua (Hacker News)](https://news.ycombinator.com/item?id=27334065)
[35] [Terra: Meta-programming a low-level language (Exotypes paper excerpt)](https://graphics.stanford.edu/~mdfisher/papers/exotypes.pdf)
[36] [Devito et al., Terra: A Multi-Stage Language for High-Performance Computing (PLDI 2013)](https://cs.stanford.edu/~zdevito/pldi071-devito.pdf)
[37] [Terra: Exotypes](https://dritchie.github.io/pdf/exotypes.pdf)
[38] [GNU C Preprocessor Internals](http://www.chiark.greenend.org.uk/doc/cpp-4.3-doc/cppinternals.html)
[40] [GCC Docs: Concatenation (gcc-4.8.5)](https://gcc.gnu.org/onlinedocs/gcc-4.8.5/cpp/Concatenation.html)
[41] [Preprocessor Macros, Token Pasting & Side Effect Traps](https://btechbrain.zainabshujat.dev/notes/programming-in-c/preprocessor-macros-and-conditional-compilation)
[42] [Macros in C: Preprocessor Directives and Best Practices (tech-champion)](https://tech-champion.com/programming/c/macros-in-c-preprocessor-directives-and-best-practices/feed)
[43] [Preprocessor - The Token Pasting (##) Operator](https://complete-concrete-concise.com/programming/c/preprocessor-the-token-pasting-operator)
[44] [The Preprocessor - C Programming (Project Lighthouse)](https://projectlighthouse.io/en/books/c-programming/pages/the-preprocessor)
[45] [Macros by example - The Rust Reference](https://doc.rust-lang.org/reference/macros-by-example.html)
[46] [Hygiene - The Little Book of Rust Macros](https://lukaswirth.dev/tlborm/decl-macros/minutiae/hygiene.html)
[47] [Hygiene and Spans (tlborm, proc macros)](https://lukaswirth.dev/tlborm/proc-macros/hygiene.html)
[48] [Span in proc_macro (std docs)](https://doc.rust-lang.org/proc_macro/struct.Span.html)
[49] [Procedural macros - The Rust Reference (mirror)](https://rustwiki.org/en/reference/procedural-macros.html)
[50] [Macro hygiene is identical for macro_rules and proc macros (ncameron pt3)](https://www.ncameron.org/blog/macros-in-rust-pt3/)
[51] [Span in proc_macro2 (docs.rs)](https://docs.rs/proc-macro2/latest/proc_macro2/struct.Span.html)
[52] [Shuttle: Reflection in Rust with procedural macros](https://www.shuttle.dev/blog/2022/12/23/procedural-macros)
[53] [Introduction to Procedural Macros in Rust (tinkering.xyz)](https://tinkering.xyz/introduction-to-proc-macros)
[54] [How do you decide when to use procedural macros over declarative ones? (users.rust-lang.org)](https://users.rust-lang.org/t/how-do-you-decide-when-to-use-procedural-macros-over-declarative-ones/58667)
[55] [RFC 550 macro future-proofing](https://rust-lang.github.io/rfcs/0550-macro-future-proofing.html)
[57] [Rust Macros: Procedural and Declarative Macro Deep Dive (dasroot.net, 2026)](https://dasroot.net/posts/2026/01/rust-macros-procedural-and-declarative)
[59] [Zig Documentation](https://ziglang.org/documentation/0.17.1)
[60] [Things Zig comptime Won't Do (matklad)](https://matklad.github.io/2025/04/19/things-zig-comptime-wont-do.html)
[61] [Zig Programming Language Blurs the Line Between Compile-Time and Run-Time (Andrew Kelley)](https://andrewkelley.me/post/zig-programming-language-blurs-line-compile-time-run-time.html)
[62] [Metaprogramming with Zig's comptime (slicker.me)](https://slicker.me/zig/comptime.html)
[63] [Zig Compile-Time Programming Guide (LearningZig.org)](https://learningzig.org/lessons/08-comptime)
[66] [Generic types can bypass eval branch quota (ziglang/zig #21324)](https://github.com/ziglang/zig/issues/21324)
[69] [Hacker News: comptime limits and compile times](https://news.ycombinator.com/item?id=47959740)
[70] [Translating C++ X-macros to Zig Comptime](https://ethanniser.dev/blog/translating-cpp-x-macros-to-zig-comptime/)
[71] [Zig's two languages (Marcel Garus)](https://marcelgarus.dev/comptime)
[73] [Zig states 'no macros' - why? (r/Zig)](https://www.reddit.com/r/Zig/comments/nto67k/zig_states_no_marcos_why_is_no_macros_considered/)
[76] [Templates - Nim Manual](https://nim-docs.readthedocs.io/en/latest/manual/templates/)
[77] [Nim Tutorial (Part III) - Macros](https://nim-lang.org/docs/tut3.html)
[78] [Nim Manual (nim-lang.github.io)](https://nim-lang.github.io/Nim/manual.html)
[79] [Nim Macros: A Comprehensive Tutorial (akhil.sh)](https://akhil.sh/tutorials/nim/nim/nims_marco_system)
[80] [macroTutorial.nim (dlesnoff)](https://dlesnoff.github.io/nimProgramming-blog/blogPosts/macroTutorial.html)
[81] [Nim Standard Library: macros module](https://nim-lang.org/docs/macros.html)
[83] [Nim Tutorial (Part III) - Typed vs untyped macro arguments (GitHub doc)](https://github.com/nim-lang/Nim/tree/version-2-4/doc/tut3.md)
[85] [GitHub issue nim-lang/RFCs #402](https://github.com/nim-lang/RFCs/issues/402)
[86] [Stack Overflow: Dirty templates with typed attributes](https://stackoverflow.com/questions/45517125/dirty-templates-with-typed-attributes)
[88] [Binding as Sets of Scopes: Notes on a new model of macro expansion for Racket (Matthew Flatt)](https://users.cs.utah.edu/~mflatt/scope-sets-4)
[89] [Binding as Sets of Scopes (POPL 2016)](https://www-old.cs.utah.edu/plt/publications/popl16-f.pdf)
[90] [Scope Sets as a Piñata for Name Resolution (typesanitizer blog)](https://typesanitizer.com/blog/scope-sets.html)
[91] [Hygienic macro - Wikipedia](https://en.wikipedia.org/wiki/Hygienic_macro)
[93] [Hygienic macro technology (Flatt et al., HOPL 2020)](https://dl.acm.org/doi/pdf/10.1145/3386330)
[94] [Syntactic Abstraction in Scheme (Dybvig, Hieb, Bruggeman, 1993)](https://guenchi.com/Scheme/doc/Syntactic%20Abstraction%20the%20Syntax-Case%20Expander.pdf)
[95] [Macros that Work Together (Flatt, Culpepper, Findler, Darais; JFP 2012)](https://users.cs.utah.edu/plt/publications/jfp12-draft2-fcdf.pdf)
[96] [Dybvig et al. mark algorithm (IU ScholarWorks)](https://scholarworks.iu.edu/dspace/bitstreams/3f729d08-c698-4430-9d04-6a782c5b9300/download)
[98] [Racket Syntax Objects (Beautiful Racket explainer)](https://beautifulracket.com/explainer/syntax-objects.html)
[99] [Lexical Scope, (Un)Hygienic Macros (Racket School, 2019)](https://school.racket-lang.org/2019/plan/tue-aft-lecture.html)
[100] [Let's Build a Hygienic Macro Expander (Matthew Flatt, Strange Loop talk)](https://www.youtube.com/watch?v=Or_yKiI3Ha4)
[103] [Racket Datum Pattern Matching (syntax/datum library docs)](https://docs.racket-lang.org/syntax/Datum_Pattern_Matching.html)
[106] [Debugging Macros (Culpepper, Felleisen et al., Northeastern)](https://www2.ccs.neu.edu/racket/pubs/gpce07-cf.pdf)
[109] [String Mixins - D Programming Language](https://dlang.org/articles/mixin.html)
[110] [The C Preprocessor vs D - D Programming Language](https://dlang.org/pretod.html)
[111] [Functions - D Programming Language (spec)](https://dlang.org/spec/function.html)
[112] [Stefan Koch | The D Blog - CTFE](https://dlang.org/blog/author/stefankoch)
[113] [Project Highlight: The New CTFE Engine (D Blog)](https://dlang.org/blog?p=491)
[115] [how to detect ctfe (D forum)](https://forum.dlang.org/thread/lqzvzygxztyqmdrwobfe@forum.dlang.org)
[116] [CTFE question (D forum)](https://forum.dlang.org/post/uvazvrxekexiowfgtxkk@forum.dlang.org)
[117] [Metaprogramming with D (D forum)](https://forum.dlang.org/thread/hmmcpgkdwulfyemopktl@forum.dlang.org)
[118] [Any way to print compile-time generated code? (D forum)](https://forum.dlang.org/thread/hiwpeajkqzulgsssdrji@forum.dlang.org)
[119] [Rust Vs Dlang (Rust forum)](https://users.rust-lang.org/t/rust-vs-dlang-i-want-more-experienced/4472)
[120] [D-style Mixins in C# (Hacker News)](https://news.ycombinator.com/item?id=4455983)
[123] [Compile-time Sequences - D Programming Language](https://dlang.org/articles/ctarguments.html)
[124] [Metaprogramming with D / Renato Athaydes](https://renato.athaydes.com/posts/testing-dlang)
[127] [Special Code String for mixins (D forum)](https://forum.dlang.org/thread/biiivwlbjeclonjmhcec@forum.dlang.org)
[129] [Concatenation (The C Preprocessor) - GCC docs](https://gcc.gnu.org/onlinedocs/cpp/Concatenation.html)
[130] [Why does the preprocessor forbid macro pasting of weird tokens? (Stack Overflow)](https://stackoverflow.com/questions/69051959/why-does-the-preprocessor-forbid-macro-pasting-of-weird-tokens)
[131] [C++ macro '##' doesn't work after '->' operator (Stack Overflow)](https://stackoverflow.com/questions/49937805/c-macro-doesnt-work-after-operator/49937925)
[133] [Duplication of Side Effects - GCC docs](https://gcc.gnu.org/onlinedocs/cpp/Duplication-of-Side-Effects.html)
[134] [What is double evaluation and why should it be avoided? (Stack Overflow)](https://stackoverflow.com/questions/39439181/what-is-double-evaluation-and-why-should-it-be-avoided)
[137] [Macro vs Inline Function in C Programming](https://embetronicx.com/tutorials/p_language/c/macro_vs_inline)
[139] [PRE00-C. Prefer inline or static functions to function-like macros (CERT)](https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/recommendations/preprocessor-pre/pre00-c)
[143] [Macro Pitfalls - The C Preprocessor (GCC docs)](https://gcc.gnu.org/onlinedocs/cpp/Macro-Pitfalls.html)
[144] [Operator Precedence Problems - GCC docs](https://gcc.gnu.org/onlinedocs/gcc-10.2.0/cpp/Operator-Precedence-Problems.html)
[145] [Macro Pitfalls - Red Hat C Preprocessor docs](https://www.acrc.bris.ac.uk/acrc/RedHat/rhel-cpp-en-4/macro-pitfalls.html)
[146] [Common C Preprocessor Mistakes (Atomic Spin)](https://spin.atomicobject.com/preprocessing-with-caution)
[147] [Common C Preprocessor Mistakes - macro parenthesization summary (sqlpey)](https://sqlpey.com/c/c-preprocessor-macro-precedence-impact)
[150] [Macros in C (tech-champion, inline comparison)](https://tech-champion.com/programming/c/macros-in-c-preprocessor-directives-and-best-practices/feed)
[152] [Debugging a macro - Coddy](https://coddy.tech/docs/c/macros)
[153] [How to debug macro? (Stack Overflow)](https://stackoverflow.com/questions/62140201/how-to-debug-macro)
[154] [Mastering C LINE Macro for Debugging and Diagnostics (macronepal)](https://macronepal.com/aws/mastering-c-line-macro-for-debugging-and-diagnostics)
[155] [Line Control - GCC docs](https://gcc.gnu.org/onlinedocs/cpp/Line-Control.html)
[156] [B. Nikolic: Debugging a collision with a CPP macro name](https://bnikolic.co.uk/blog/debug-macro-name-collision)
