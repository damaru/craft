#ifndef SC_BASE_CODES_H
#define SC_BASE_CODES_H

/* Diagnostic codes of spec/language.md 15.2, one enumerator per table row. */
enum {
    E_001 = 1,   /* Conflicting access to a value while a borrow of it is live */
    E_002 = 2,   /* Use of a moved or freed value; move out of a field, an index, a dereference or a borrow */
    E_003 = 3,   /* Write, or a `self: mut` call, through a shared borrow or `dyn_ref` */
    E_010 = 10,   /* Missing, ambiguous or incorrect lifetime annotation on a borrow result, or a returned borrow needing an unstated outlives bound, or a borrow of a temporary owner that outlives its temporary scope */
    E_011 = 11,   /* Borrow from an arena used after the arena was destroyed */
    E_012 = 12,   /* `free` applied to a `gc` value or a non-owned pointer */
    E_013 = 13,   /* `gc` allocation outside the GC arena or its rules: an owner inside `gc(T)`, or a GC-carrying type in untraced storage */
    E_014 = 14,   /* Closure outlives a borrow it captured; a borrow captured by an `own` or `gc` closure */
    E_015 = 15,   /* Element borrow held across growth or rehashing of its container (the E001 conflict, reported with the growth call named) */
    E_016 = 16,   /* Closure passed where a function pointer is expected */
    E_017 = 17,   /* Borrow outlives its source: a borrow of a local, or of a body-local region, flows into a result or into a place that outlives the body, or its source is dropped or moved before the borrow's last use */
    E_018 = 18,   /* Capture list does not name an outer variable the body uses, or an entry's mode does not fit the closure kind (`^x` in a shared stack closure) */
    E_019 = 19,   /* A function declared `diverges` may return: its body contains a `return`, or its exit node is reachable; the diagnostic names one path */
    E_100 = 100,   /* Invalid token: a character outside the source alphabet, an unterminated string (a raw string is E115), character literal or comment, or an invalid escape */
    E_101 = 101,   /* Identifier character directly after a numeric literal (there are no literal suffixes) */
    E_102 = 102,   /* Duration literal does not fit `u64` milliseconds */
    E_103 = 103,   /* `$` outside the token tree of a `quote_form` */
    E_104 = 104,   /* Unbalanced token tree in a `quote_form` or in an untaken `when` branch */
    E_105 = 105,   /* Struct literal in a condition position without parentheses */
    E_106 = 106,   /* Chained comparison (`a < b < c`) or chained `or` */
    E_107 = 107,   /* Assignment used as an expression, or chained assignment */
    E_108 = 108,   /* Different bitwise operators mixed without parentheses */
    E_109 = 109,   /* `switch` used; the diagnostic names `match` */
    E_110 = 110,   /* C preprocessor directive (`#include`, `#define`, `#if`, ...) in Craft source; the diagnostic names the Craft form */
    E_111 = 111,   /* One-element tuple or empty tuple `()` */
    E_112 = 112,   /* A surface head outside its declaration position or with the wrong result domain: `comptime` not before `fn`, `macro` not at item start, `macro ... -> prop` (use `theorem`), `theorem` with a non-proposition result, or `@` outside the deprecated `fn @` alias */
    E_113 = 113,   /* Reserved word used as an identifier, or a word from another language (`let`, `impl`, `trait`, `case`, `do`) used as one; the diagnostic names the Craft form */
    E_114 = 114,   /* Any other syntax error: the input does not match grammar.md */
    E_115 = 115,   /* Unterminated raw string literal: no closing `"` followed by the same number of `#` before the end of the file */
    E_116 = 116,   /* Intrinsic declaration (an `fn` or `comptime fn` with `;` in place of a body, a body-less `macro` naming this rule and the canonical form, a `struct` with `;` in place of its field list (Q157), or a `const` without an initializer) outside a compiler-provided unit */
    E_117 = 117,   /* Rest parameter (`name: ...C`) that is not the last parameter, or in anything other than a `comptime fn` or `macro` (a run-time function, a requirement operation, a closure) */
    E_200 = 200,   /* Unresolved name */
    E_201 = 201,   /* Name declared twice in a block, or a name that shadows a name of an enclosing block */
    E_202 = 202,   /* Import cycle; the diagnostic names the cycle */
    E_203 = 203,   /* Ambiguous unqualified name brought in by two imports */
    E_204 = 204,   /* Private item, or private field, used outside its unit */
    E_205 = 205,   /* Pragma in the wrong place: a file pragma that is not the first item, or an item pragma not directly before an item */
    E_206 = 206,   /* Pragma attached to an item it does not apply to */
    E_207 = 207,   /* Pragma given twice for one file or item */
    E_208 = 208,   /* Unknown pragma */
    E_209 = 209,   /* User item or hand-written foreign declaration whose name is a prelude name */
    E_210 = 210,   /* One name defined as both a runtime and a compile-time function in one scope */
    E_211 = 211,   /* Two `test` items of one unit with the same name */
    E_212 = 212,   /* A `test` item whose name is not a string literal */
    E_213 = 213,   /* A `test` item that is not at item level (inside a function, block or another item) */
    E_214 = 214,   /* Use of a feature whose binding is not selected: `gc(T)`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`, `Dyn` or a dynamic file with `--gc-binding=none`; or (Q171, Q172) a use of a **binding-backed item** of a library module whose binding family is not selected (for example `fs.read_dir` with `--os-binding=none`) or whose target C-library capability is false (for example `setjmp` without `c_setjmp`). Reported at the use (the call or function-value expression), never at an import, naming the item and the option or target-file field, with a fix-it */
    E_300 = 300,   /* Type mismatch */
    E_301 = 301,   /* Declaration, literal element or field without an initializer whose type is not `Zeroable` */
    E_302 = 302,   /* Non-exhaustive `match`: missing variants (listed) or a missing `default` arm */
    E_303 = 303,   /* Redundant `default` arm on an exhaustive `match` (warning) */
    E_304 = 304,   /* Value moved into, or borrow captured by, a task whose type is not `Send` (or not `Sync` for a shared borrow); task result not `Send` */
    E_305 = 305,   /* Inference would have to choose an ownership or borrow mode for an omitted type; the diagnostic suggests the written form */
    E_306 = 306,   /* Range index, or `raw_ptr` of an array, applied to a value that is not a place (and, for a range index, not of type `slice`, `slice_mut` or `str`) in run-time code */
    E_307 = 307,   /* Tuple field `t.N` out of range */
    E_308 = 308,   /* Argument of the wrong kind: a type where a value is expected, or a value where a type, constant or syntax category is expected */
    E_309 = 309,   /* Generic call with some but not all of its type and constant arguments */
    E_310 = 310,   /* Compile-time call yields a syntax node of the wrong kind for its position */
    E_311 = 311,   /* Type cannot be inferred; an annotation is needed */
    E_312 = 312,   /* Infinite type (occurs check) */
    E_313 = 313,   /* Integer literal out of range for its type */
    E_314 = 314,   /* Conversion with `as` that the language does not allow */
    E_315 = 315,   /* `const(T)` used other than as the pointee of a raw pointer */
    E_316 = 316,   /* `select` that can wait but has no `cancelled` arm, or a `select` arm whose operation is not `recv`, `send`, `timeout`, `cancelled` or `default` */
    E_317 = 317,   /* `start` children of one `scope` with different `Result` error types */
    E_318 = 318,   /* Constant memory ordering not allowed for the atomic operation */
    E_319 = 319,   /* `void` used as the type of a binding, parameter, array or slice element, or pointee of `own`/`ref`/`mut`/`gc`, or a `void` payload given a value */
    E_320 = 320,   /* Arena allocation (`alloc`, `alloc_slice`) of a type that needs a drop */
    E_321 = 321,   /* A type that satisfies `Deref` declares a method with a `self` receiver; its operations are qualified associated functions */
    E_322 = 322,   /* `match` outside the declaring unit on an enum declared with `pragma(non_exhaustive)`, with no `default` arm; the diagnostic names the pragma (Q173) */
    E_323 = 323,   /* `typeof` applied to a type; its operand is a value expression */
    E_324 = 324,   /* `typeof` result mentions a lifetime in a `pub` signature or a field, where it cannot be named */
    E_325 = 325,   /* Circular `typeof`: the operand's type depends on the type being declared */
    E_326 = 326,   /* Enum underlying type is not a fixed-width or C-ABI integer type */
    E_327 = 327,   /* Enum discriminant is not a compile-time constant of the underlying type, or `= e` on a payload variant of an enum without an underlying type */
    E_328 = 328,   /* Enum discriminant does not fit the underlying type */
    E_329 = 329,   /* Duplicate enum discriminant */
    E_330 = 330,   /* `vec(T, N)` with an element type that is not an integer or float type, or `N` not a power of two from 1 to 64 */
    E_331 = 331,   /* `shuffle` index that is not a compile-time constant or is out of range */
    E_332 = 332,   /* Lifetime parameter not used by any field (use `Held(a, T)` for a lifetime with no borrow field) */
    E_400 = 400,   /* Unsafe operation outside an `unsafe` block, or call of an `unsafe` function outside one */
    E_401 = 401,   /* Read, write, or borrow of a `var` global outside `unsafe` */
    E_402 = 402,   /* Foreign declaration incompatible with the `cinclude`d header, the C99 library prototype, or another declaration of the same name; or an exported `pub extern "C" fn` name that is a C keyword, a reserved identifier, or begins with `sc_` */
    E_403 = 403,   /* `goto` outside `unsafe`, into the scope of an owner or a `defer`, or backward over an owner declaration or a `defer` */
    E_404 = 404,   /* Missing or stale interface of an imported unit, including one recorded under a different target configuration, when the implementation reports instead of rebuilding (Q158) */
    E_405 = 405,   /* The C compiler rejected the generated C (an internal error unless foreign C is involved) */
    E_406 = 406,   /* Link failure: an unresolved or duplicate C symbol, a binding built for another ABI, or (Q158) units that cannot be rebuilt (prebuilt interface and object without source, a hand-assembled link) compiled under different target configurations */
    E_407 = 407,   /* `setjmp` used outside the C99 7.13.1.1 positions or as a value (a transparent `unsafe { setjmp(..) }` block counts as the call; a `match` on `setjmp` with a binding pattern, a guard or a `default` that names the value is a use as a value, Q157), or a function that calls `setjmp` declares an owner local or contains `defer` */
    E_408 = 408,   /* Layout-model disagreement: the generated C layout check of a compile-time `sizeof`, `alignof` or `meta.offset_of` failed; the diagnostic names the type, the target and both values */
    E_409 = 409,   /* A C compiler option that breaks IEEE 754 semantics was given to the build driver: `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` or `/fp:fast` (a build error naming the option) (Q172) */
    E_410 = 410,   /* Attribute, primitive type or lowering not available on the selected target or C compiler family */
    E_500 = 500,   /* Proof or law not accepted by the checker */
    E_501 = 501,   /* Types not comparable: a term has no normal form (trap or fuel) */
    E_502 = 502,   /* Neutral type where equality is needed; a fact is required */
    E_503 = 503,   /* Proof depends on unsafe, foreign, allocation, mut writes or var globals */
    E_504 = 504,   /* Recursive proof definition fails the structural termination check */
    E_505 = 505,   /* Requirement has no satisfaction for the given type arguments */
    E_506 = 506,   /* Two satisfactions of one requirement for the same type arguments, or two overlapping generic satisfactions, or a type that satisfies both `AsSlice` and `AsStr` ("range-index view satisfied twice") */
    E_507 = 507,   /* Satisfaction written outside the unit that declares the requirement or the head type of its first argument after peeling transparent wrappers (and, for `Drop`, `unsafe satisfy` and methods, outside the type's unit, with the declared type itself as first argument) */
    E_508 = 508,   /* Satisfaction clause beyond what the requirement allows */
    E_509 = 509,   /* judge rejects a law, a borrow certificate or a `requires` discharge certificate that the main checker accepted */
    E_510 = 510,   /* old(x) used outside ensures, or on a parameter that is not mut */
    E_511 = 511,   /* eval(e) of an expression with no compile-time value, or a `static_assert` condition that is not a `bool` (legacy number; compile-time group) */
    E_512 = 512,   /* Generic body uses an operation its constraints do not allow */
    E_513 = 513,   /* `requires` or `ensures` expression (or a function it calls) is not contract-pure */
    E_514 = 514,   /* Obligation below the gate level, or open (a failed obligation reports its own code) */
    E_515 = 515,   /* A `theorem` with a body is discharged with a mode other than `by proof` */
    E_600 = 600,   /* Compile-time code ran out of fuel; the diagnostic names the function and the steps used */
    E_601 = 601,   /* `error("msg")` called, or another compile-time call failed */
    E_602 = 602,   /* `when` condition is not a compile-time `bool` */
    E_603 = 603,   /* Floating-point value in compile-time code */
    E_604 = 604,   /* Splice `$name` whose name is not a parameter or `const` of the enclosing `comptime fn` */
    E_605 = 605,   /* Quote of the wrong syntax category for its declared refinement */
    E_606 = 606,   /* Cycle between compile-time expansion and the type of an item it needs */
    E_607 = 607,   /* Reflection misuse: a `std/meta` structure query on a type of the wrong kind (`fields_of` of a non-struct, `variants_of` of a non-enum), or on a type not yet declared at the call; also `meta.ident` of a string that is not a valid identifier or is a reserved word, and `meta.ident_text`/`meta.literal_text` of a node of the wrong kind (Q168) */
    E_608 = 608,   /* Compile-time-only type (`type`, `token`, `prop`, or an aggregate holding one) used at run time: a local, a run-time parameter or result, a field of a run-time type, an allocation, a run-time generic argument, or `sizeof`/`alignof` of one */
    E_609 = 609,   /* `sizeof`, `alignof` or `meta.offset_of` of an abstract type (a type parameter) in a compile-time position (array length, `when`, `eval`, top-level `const`, pattern, proof term) */
    E_610 = 610,   /* `embed` or `embed_str`: file not found or unreadable */
    E_611 = 611,   /* `embed` or `embed_str`: path outside the permitted roots (sandbox escape) */
    E_612 = 612,   /* `embed` or `embed_str`: the path is not a regular file (after following symlinks) */
    E_613 = 613,   /* `embed` or `embed_str`: file larger than `--embed-max` */
    E_614 = 614,   /* `meta.parse`: the text is not exactly one fragment of the requested category -- a lexical error, an unbalanced token tree, empty/whitespace-only text, trailing tokens, or a construct the grammar rejects (E615 stays reserved for a `cat: str` fallback and is unused) */
    E_616 = 616,   /* `meta.eval`: eval nesting exceeds the `--ct-eval-depth` limit (default 32) */
    E_617 = 617,   /* Expansion output budget exceeded (`--ct-nodes`): the nodes emitted by one expansion, including duplicated splice trees, exceed the limit */
    DIAG_CODE_COUNT = 123
};

/* Provisional code for Q190, outside the 15.2 table and DIAG_CODE_COUNT. */
#define E_399 399

#endif
