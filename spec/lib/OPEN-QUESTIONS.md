# Standard library: consolidated decision list

Date: 2026-12-05. Status: draft, produced by the consistency pass over `spec/lib/*.md`. Companion to `spec/lib/README.md` and `spec/stdlib.md`.

Every module file keeps its own numbered questions (`L-<module>-<n>`); this file collects the ones that need the user, merges the ones that are one decision seen from several modules, and says which file to read for the detail. Ids are the original ids. An entry is: problem, options, recommendation. Questions that were conflicts between module files and are now settled are listed in the table below and marked "resolved in consistency pass" in their files; they are not repeated.

Groups: **A** conflicts with or gaps in the language documents (only a language-document change can fix them; the module files state what they assume meanwhile), **B** cross-module and tier decisions, **C** per-module API choices.

## Settled in the consistency pass (for review, not decisions)

| Topic | Result | Ids |
|---|---|---|
| Formatting sink | `std/fmt` owns `FmtSink`; `std/io` has one adapter `IoSink(a, W)` plus `io.write_fmt`; `std/vec` and `std/str` write `FmtSink(Vec(u8))` and `FmtSink(String)`; no per-type sinks, no `SinkAdapter` | L-io-1, L-fmt-2, L-fmt-3 |
| `IoErrKind` | eight kinds added (`DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset`); one status-to-kind table in `os.md` §9.2; no `Other` workarounds | L-os-6, L-fs-1, L-net-1, L-process-8 |
| Capabilities | `std/target` declares `DEBUG` and sixteen `HAS_*` constants | L-os-2, L-assert-3 |
| `Mutex.lock_nc` | added to `std/sync` as (new), binding op `sc_mutex_lock_nc`; `std/log` uses it | L-log-2, L-sync-9 |
| Timeouts | library-wide `timeout_ms: u64`; `Duration` conversions documented in `time.md` §2; `net` setters renamed to `timeout_ms` | L-sync-8, L-process-2 |
| `std/test` vs `std/assert` | disjoint names, relationship stated in both files | L-test-6 |
| `Hash` | `hash.md`, `map.md`, `derive.md`, `str.md` agree (`hash(x: ref(T)) -> u64`, law `consistent`, `combine`); the `Map` example no longer re-satisfies `Hash(u32)` | L-map-1 (location resolved: `std/hash`, A24, Q156) |
| `AllocErr` | single home `std/mem`; `std/vec`, `std/str`, `std/map` import it; `String.try_*` added | L-vec-7, L-str-8, L-mem-10 (home still B3) |
| Error plumbing | only `std/error` provides an `ErrFrom` (the generic `own(ErrObj)` one, Q138); hosted I/O shares `IoErr`; `NetErr.to_io`; `ErrObj.from_error` for applications | L-net-6, `error.md` |
| `OsEntropy` | declared in `std/os` §6.7 (capability `HAS_ENTROPY`, `sc_os_entropy`) | L-rand-1 |
| Stream lock | `sc_stdio_lock`/`sc_stdio_unlock` declared in the OS binding table | `log.md` §9 |
| Dangling items | `IoErr.from_os` (nonexistent) replaced by the status table; `time.md` now depends on `std/hash`/`std/fmt`; `stdlib.md` has a Spec column and its `std/assert` row no longer lists `unreachable` | L-assert-1, L-time-8 |

---

## A. Conflicts with or gaps in the language documents

**Status (2026-12-05): all A items (A1–A28) decided with the designer session and applied to the language documents; see `spec/lib/DECISIONS-A.md` (Q137–Q163, applied; Q164–Q166 are the user's syntax decisions taken alongside).**

**A1. `Vec` and `Drop` (`memory.md` §2a wording).** Resolved (Q137). L-vec-2 (`vec.md`), L-dyn-3 (`dyn.md`). `memory.md` §2a says `Vec`/`Map` satisfy `Drop` "exactly when their element types need a drop". Read literally `Vec(u8)` has no `Drop`, is a struct of `ptr`, `usize`, `usize`, and is therefore `Copy` (`language.md` §9.8): two copies would share one buffer, and `String` could not be built on it. The library reads the sentence as "element drops run exactly when `T` needs a drop" and makes every `Vec(T)` and `Map(K, V)` an owner with `Drop`. Consequence: `Vec(Dyn)` needs a drop, so `DynList`/`DynMap` cannot hold a `Vec` and use private collectable storage. Options: (a) amend `memory.md` §2a to the owner reading; (b) keep the wording and give non-drop element types a `Copy` handle with collectable storage (then `Vec(u8)` is not an owner, which breaks `String`). Recommendation: (a).

**A2. Orphan rule versus `IntoIter` for borrowed containers (`rules.md` H.3).** Resolved (Q138). L-vec-3, L-map-3, L-error-4. `modules-and-tooling.md` §2 gives `std/vec` and `std/map` the `IntoIter` satisfactions for `ref(a, Vec(T))` and `mut(a, Vec(T))`, but a builtin constructor such as `ref` has no head type, so by H.3 the only legal place is the requirement's unit (the prelude): `std/vec` may not write them (E507). The same rule blocks a generic `ErrFrom(own(ErrObj), F)` and `Error(own(T))` (L-error-4). Options: (a) amend H.3 so that the head type is found through `ref`/`mut`/`own` (the first declared struct or enum inside); (b) make those satisfactions prelude entries; (c) drop `for x in &v` and iterate with `v.iter()`. Recommendation: (a): it also makes `std/error`'s boxed-error satisfactions legal.

**A3. Range indexing on `Vec` and `String` (`language.md` §4.3).** Resolved (Q139). L-vec-4. `a[lo..hi]` is defined for array, slice and `str` places, but the anchored examples write `raw[..]` on `Vec(u8)`. The module files take it as `as_slice()` plus the range. Options: (a) state that a library type with `as_slice`/`as_str` is range-indexable (a `Range` requirement family); (b) require `v.as_slice()[lo..hi]` and fix the examples. Recommendation: (a), since `String`, `Vec`, `CString` all want it.

**A4. Equality for `str`, slices, tuples and payload enums (`generics.md` §4, `language.md` §4.4, §7.1).** Resolved (Q140). L-hash-1, L-str-4, L-assert-6, L-str-6, L-hash-5. `==` is not defined on them and the prelude `PartialEq`/`Eq` covers only integers, `bool`, `char` and plain enums, so `Hash(T) where Eq(T)` cannot be satisfied by `str`, `String`, tuples or `Option`: string-keyed `Map` and `Set`, `Hash(String)`, `assert_eq` on text are impossible. Options: (a) the prelude gains content-equality satisfactions for `str`, `[]T`, `[N]T`, tuples and `Option(T)` when `T` has them; (b) `std/str` declares `Eq` for `String` only (legal there) and borrowed text keys are not supported; (c) `Map` takes a separate `KeyEq` requirement. Recommendation: (a), with the `Hash` satisfactions then written in `std/hash` (`hash_str` is already the intended body). This is the single largest functional gap in the collections.

**A5. Equality and ordering through borrows (`generics.md` §4).** Resolved (Q140). L-map-2, L-vec-6, L-test-3, L-slice-1, L-derive-3, L-mem-8. `PartialEq.equals(a: T, b: T)`, `PartialOrd.lt` and the rest take operands by value; for a non-`Copy` `T` a call consumes both. `std/map` cannot compare a stored `String` key with a lookup key, `Vec` has no equality, `expect_eq` is limited to `Copy` types, `std/slice` assumes operators on an abstract `T` borrow, and a derived `Eq` for a type with an owner field fails with E002. Options: (a) change the prelude operations to take `ref(T)` operands (affects Q93, Q94, `==` lowering, the proofs of `rules.md` B); (b) add borrowed twins (`eq_ref`, `key_eq`) beside them and let `==` on non-`Copy` operands bind to them; (c) restrict `K` and elements to `Copy`. Recommendation: (a) or (b) decided together with A4; until then every library API that needs equality is restricted to `Copy` or takes a function.

**A6. `fn @json` call syntax (`dyn.md`, `grammar.md` §2.8).** Resolved (Q141). L-json-1. The macro is given a brace-delimited token tree (`json({ "a": [1, 2] })`), but a compile-time call takes `expr`/`type` arguments and `{ ... }` is a block. Options: (a) pass a string literal holding the JSON (`json("{...}")`; no grammar change, no interpolation); (b) add a `name{ token_tree }` macro-call form (also useful to `quote`). Recommendation: (a) for v1; (b) later.

**A7. Home of the task operations (`concurrency.md` §2 versus `stdlib.md` §1).** Resolved (Q142). L-sync-1. `concurrency.md` lists `join`, `cancel`, `sleep`, `checkpoint` and `Cancelled` as functions in `std/sync`; `stdlib.md` and `modules-and-tooling.md` treat them as prelude, and `std/sync` is the hosted tier. Options: (a) amend `concurrency.md` §2 to say prelude (a task needs no hosted import); (b) keep them in `std/sync`. Recommendation: (a).

**A8. `Zeroable` versus `Drop` for the lock types (`concurrency.md` §7.2, `language.md` §9.8).** Resolved (Q143). L-sync-4. §7.2 says the storage types are `Zeroable`; §9.8 makes every `Drop` type non-`Zeroable` and `Mutex`/`RwLock` have `Drop`. `var m: Mutex(T);` without initialiser is therefore rejected while all-zero storage is the unlocked state. Options: keep and say so in §7.2 (constructing with `Mutex.new` is required); or let a type be `Zeroable` and `Drop` when its zero value is valid. Recommendation: keep.

**A9. Thread-binding ABI additions (`concurrency.md` §5.1, §7.4).** Resolved (Q144). L-sync-9, L-log-2, L-sync-6. `Mutex.lock_nc` needs `sc_mutex_lock_nc`; the library also assumes a cancellation-aware OS binding (`os.md` §9.2) with a per-task wake object that `concurrency.md` §7 does not define. Options: (a) add `sc_mutex_lock_nc` to `sc_thread_abi_1` before it is frozen, and let `concurrency.md` §7 refer to the OS binding for the wake object; (b) implement `lock_nc` as `try_lock` plus sleep slices (no ABI change, poor under contention). Recommendation: (a).

**A10. `embed` versus `requirements.md` Q20.** Resolved (Q145). L-meta-1. Q20 says `embed("file")` is "not part of the language; it is not specified"; `stdlib.md` §5 and `meta.md` specify it (sandbox, `--embed-allow`, hash in the `.sci`, file reads in compile-time code). Options: (a) amend Q20's wording to "not part of the core language, specified in `std/meta`" and add the staleness and sandbox rules to `modules-and-tooling.md` §5; (b) drop `embed`. Recommendation: (a) if `embed` is wanted at all; it is the one feature that makes the build depend on files outside the source list.

**A11. `size_of` versus the reserved `sizeof`.** Resolved (Q146). L-meta-2. `sizeof` is reserved with no grammar (`language.md` §1.4, Annex B); `meta.md` provides `size_of(T)`/`align_of(T)` as library functions. Options: (a) keep `size_of`, keep `sizeof` reserved, and add a diagnostic that names `size_of` (as E109 does for `switch`); (b) make `sizeof(T)` a language form. Recommendation: (a), with the Annex B and §1.4 edits.

**A12. `compile_error` versus prelude `error`, and intrinsic units.** Resolved (Q147). L-meta-3, L-meta-4, L-meta-8, L-meta-7. `compile_error(msg)` is `error(msg)` under another name; the `std/meta` intrinsics are bodiless `fn @` (grammar requires a block); `Field` holds a `type` and an `ident`, which `language.md` §3.2 does not list as a compile-time struct; the diagnostics are all E601. Options: keep `static_assert` only and use `error`; declare `std/meta` (and `std/target`) compiler-provided units like the prelude (documented as exposition only); state in §3.2 that a struct of compile-time values may hold `type`; add E607 to E610 for reflection, layout, embed and misuse errors. Recommendation: all four, as the file proposes.

**A13. `main` lowering for `args()`.** Resolved (Q148). L-os-1. `std/os.args()` needs `argc`/`argv`, so a program that links `std/os` gets `int main(int argc, char **argv)` with `sc_os_init` as first statement; `language.md` §2.3 lowers `void main` to `int main(void)` with no startup call. Options: (a) the generated `main` always has `(argc, argv)` and calls the init when `std/os` is linked (amend §2.3); (b) drop `args()` and require `main(argc, argv)` with an `unsafe` conversion. Recommendation: (a).

**A14. No diverging library functions.** Resolved (Q149). L-os-5, L-cli-8, L-assert-4, L-test-1. `os.exit` and `cli.parse_or_exit` never return but are declared `-> void` because no user function may diverge (`language.md` §8.2, Q133); the checker treats the code after them as reachable (and `trap`/`unreachable` are special). Related: whether a branch ending in a diverging call contributes the negated condition after an `if` (`rules.md` C.3 says `return` only), which makes `assert` a way to discharge `requires`. Options: accept `void` and document the hazard; or allow an annotated library function (`-> never` or `diverges`) and extend C.3 to it. Recommendation: allow it for library functions; extend C.3.

**A15. `select` over sockets and pipes (`concurrency.md` §5.5).** Resolved (Q150). L-net-3. `select` waits on `Channel` operations only, so one task cannot wait for "socket readable or channel message"; today a task per source feeds a channel. Options: leave; add arm kinds for readiness of an OS handle (needs a binding operation); add `std/net` channel adapters. Recommendation: leave for v1, revisit with the OS binding.

**A16. Proof language: `forall`, function-valued law parameters.** Resolved (Q151). L-induct-1, L-induct-4, L-induct-6. `rules.md` has no `forall` and `grammar.md` §2.5 no dependent function type, but induction principles quantify over `k`; `by test` laws cannot sample function values (`cong`, motives). Options for the step hypothesis: (a) a prelude `forall(x: T, P(x))` (dual of `exists`); (b) named binders in prop-kinded function types; (c) take the step as the name of a proof def. State in §C.5 that function values are legal in proofs and that such laws are `by proof` only. Recommendation: (a) and the §C.5 statement.

**A17. Macro facilities: token-list splicing and several items from one `fn @`.** Resolved (Q152). L-derive-10, L-derive-1, L-derive-6. `$name` splices one token; a derive cannot build a comma-separated `(A: type, B: type)` list or a `where` clause (the generic case of `derive`), and §3.5 says a `fn @` returns one node although `derive_eq` must write `PartialEq` and `Eq`. Options: allow `$name` of a `[]token` in list position (or `join(sep, parts)` helpers in `std/meta`), and allow an item-level quote to hold several items. Recommendation: both, as `derive.md` §5.0 needs them; without them derives work for non-generic types only.

**A18. Macro call-site positions and stringification.** Resolved (Q153). L-assert-2, L-test-5, L-error-2, L-log-1. `assert`, `expect*`, `ErrObj.new` and the `log` convenience wrappers need the caller's `file()`/`line()` and, for `assert`, the condition text. `language.md` §3.1 defines `file()`/`line()` as the current position without saying whether a position inside a spliced `quote` is the macro definition or the call site; there is no stringify of an `expr`; `line()` is an `i32` literal where fields are `u32`. Options: state that spliced tokens report the call site; add `expr_text(e)` (prelude or `std/meta`); make `line()` return `u32` or allow the cast. Recommendation: all three; otherwise assertion failures name library lines and carry generic messages.

**A19. Trait objects in static code, requirement signatures.** Resolved (Q154). L-fmt-5, L-fmt-4, L-error-3a. `fmt` (and `log`) rely on `dyn_mut`/`dyn_own` in static files (`generics.md` §5, `rules.md` H.6) while `dyn.md` §5 says a static file's C output has "no dynamic dispatch"; `Error.message(a: lifetime, ...)` is not object-safe under "no compile-time parameters of its own"; `f: ^Formatter(_)` elides a lifetime in a requirement signature (`borrow-checker.md` §10.6). Options: reword `dyn.md` §5 to "no `Dyn` dispatch and no unnamed dispatch"; exempt lifetime parameters (erased) from the object-safety rule; confirm lifetime elision in requirements. Recommendation: all three.

**A20. Guards, `Deref`, and exclusive guards from shared borrows.** Resolved (Q155). L-cell-1, L-cell-2, L-cell-6 (and `Mutex` guards, L-sync). `memory.md` §2b and `concurrency.md` §5 say guards "deref-borrow" to `ref(_, T)`/`mut(_, T)`, but `language.md` §7.2 (Q122) defines deref-borrow only for `own(T)` and `gc(T)`; `RefMut` produces an exclusive guard from a shared borrow of the cell, which `borrow-checker.md` §10.4 has no rule for. Options: a prelude `Deref`/`DerefMut` requirement used by `&g`, auto-deref and `g.field` (accessors stay as the underlying operations); confirm that §10.4 needs no change because the library is `unsafe` inside. Recommendation: both.

**A21. `where` on `struct` declarations.** Resolved (Q156). L-cell-4. `Cell(T)` requires `Copy(T)` only on `new` because `grammar.md` §2.2 gives structs no `where` clause, while `generics.md` §3 writes `union U(T: type) where Copy(T)`. Decide whether `struct` (and `union`) get a `where` clause. Recommendation: yes; it removes a class of "constructor-only" constraints.

**A22. `setjmp` as an intrinsic.** Resolved (Q157). L-setjmp-1, L-setjmp-2, L-setjmp-4, L-setjmp-6. `setjmp` is allowed only in `unsafe` as a whole controlling expression (E407), so `match unsafe { sj.setjmp(^jb) }` is not literally the controlling expression; a binding pattern on the return value cannot be lowered in C99; `JmpBuf` must be a compiler-known type (zeroable, not `Copy`, no drop, `jmp_buf` size); the path spelling of the import differed between files. Options and recommendation as in the file: treat a block whose only content is the call as transparent, keep the no-binding restriction, make `JmpBuf` compiler-known like `Atomic`. Q157 fixed the spelling: standard library imports are bare with the extension, `include(std/setjmp.sc)`.

**A23. Tooling and diagnostic-table additions.** Resolved (Q158). L-test-2, L-test-4, L-meta-7, L-target-6, L-target-1, L-target-2, L-target-3, L-target-4. Needed edits to `modules-and-tooling.md` §5 and `language.md` §15.2: the `safec test` command and its exit-status reuse of `rules.md` D.2; codes for duplicate test names, non-literal names and `test` inside a block; the target-configuration options (`--target`, `--endian`, `--freestanding`, `--release`, `--os-binding`, `--gc-binding`, `--ptr-bits`); the configuration hashed into every interface and E406 when two units differ; how `HAS_GC` avoids the circularity of "linked only when a unit names it"; `HAS_THREADS` tied to the binding name. Recommendation: accept the file proposals; they are small edits, but without them `std/target`, `std/os`, `std/test` cannot be built.

**A24. `Hash` location and the example header.** Resolved (Q156). L-hash-2, L-map-1. `modules-and-tooling.md` §2 and `examples/map.sc` still declare `Hash` in `std/map`; `stdlib.md` and the library move it to `std/hash` (a second declaration is E506), and the example's `include(std/vec.sc)` header needs fixing. Recommendation: move it, edit the two documents (Tier 1 hashing must not depend on tier-2 collections).

**A25. Trap messages carry no values.** Resolved (Q160). L-assert-5, L-fmt-7, L-cell-3. `trap(msg)` takes `str(static)` only, so `assert_eq` cannot print "left: 3, right: 4" and `RefCell` cannot name its type. Options: (a) leave values to `std/test`; (b) a freestanding failure hook defined in `language.md` §14.4 that the trap routine calls with a `fmt` sink; (c) formatted messages from a stack buffer. Recommendation: (a) now, (b) later; fixed texts for `RefCell` until `std/meta` is Specified.

**A26. Assumed language behaviour to confirm.** Resolved (Q161). L-math-6, L-encoding-5, L-rand-7, L-str-2, L-error-5, L-os-3. Small points several files rely on: `1.0 / 0.0` and `0.0 / 0.0` are legal float constant expressions (`INFINITY`, `NAN`); `Result(void, E)` with `or else` as a statement; struct literals of `bool` fields in a `pub const`; field-less structs and the literal `os.OsEntropy{}` have a defined C layout; `CStr.from_lit` accepts only a whole literal (or a `fn @cstr`); the module that owns `errno()`/`set_errno` (Annex B says only "Library"); `str` bytes pass through WTF-8 on Windows. Recommendation: confirm each in the owning section; none changes a design.

**A27. Anchor wording and signature spelling.** Resolved (Q162). L-mem-3, L-mem-4, L-mem-7, L-sync-3, L-sync-7, L-utf8-3, L-utf8-5, L-str-3, L-str-5, L-cell-5, L-induct-4. The anchors write `mut(a, []T)` for `alloc_slice` (canonical: `slice_mut(a, T)`), do not say whether an arena borrow after destruction is E011 or E017, do not say `Arena` is interior-mutable, give `cas` a `Result(T, T)` without saying which side is which, write `ch.send(val)` without a receiver, omit `utf8.encode`/`Utf8Err`/`Index(String)`, mix `CStr.from_ptr(a, ...)` with `CStr(a).as_ptr(...)`, and leave `Cell(T)` `Zeroable` unstated. Recommendation: update each anchor to the library reading (listed per id); none is a design choice.

**A28. Borrowed-key lookup for `Map` (raised in the A4/A5 discussion).** Resolved (Q163). `Map(String, V).get(k: str)` needs `hash(String) == hash(str)` for equal content and a way to name the borrowed key type (Rust's `Borrow`). Options: (a) a determining prelude requirement `KeyView(K, Q)` (`String -> str`, `Vec(T) -> []T`) with a law that the view hashes and compares like the owner; (b) reuse `AsStr`/`AsSlice` (A3) as the key view, with the same law; (c) lookup only by `ref(K)`. Decided: see DECISIONS-A.md A28 (Q163).

---

## B. Cross-module and tier decisions

**B1. The `std/error` / `std/str` / `std/fmt` dependency cycle.** L-error-1, L-str-7, L-fmt-2 (consequence), L-vec-7 (consequence). `ErrObj` owns a `String`, so `std/error` imports `std/str`; `std/str` satisfies `Error(NulErr)` and so imports `std/error`; `std/utf8`, `std/cell`, `std/fmt` import it; and after this pass `std/str` and `std/vec` import `std/fmt` for `FmtSink`, which imports `std/error`. A cycle is E202 (`language.md` §2.1), and `std/error` is catalogued Tier 1 although `ErrObj` needs the allocator. Options: (a) move `Error` (and `ErrFrom`, already prelude) into the prelude and keep `ErrObj` in `std/error` (Tier 2); (b) split `ErrObj` into a second unit; (c) write all `Error` satisfactions of other modules inside `std/error`. Recommendation: (a). It also removes the `std/error` entry from every Tier 1 module's dependency list.

**B2. `Arc`, `Atomic` and the tier of `std/mem`.** L-mem-1, L-mem-2, L-sync-2, L-mem-10. `std/mem` is Tier 1 but `Arena`, `Rc`, `Arc` allocate, and `Arc` uses `Atomic(u64)` of the Tier 3 `std/sync`; `std/vec`, `std/str`, `std/map` now import `std/mem` for `AllocErr`, so a Tier 2 collection depends transitively on a Tier 3 module. Options: (a) move `Atomic` and `Ordering` to a Tier 1 `std/atomic` (no OS needed on bindings with atomics) and move `Arena`/`Rc`/`Arc` to Tier 2 (slice helpers stay Tier 1); (b) put `Arc` in `std/sync`; (c) document that `Arc` exists wherever atomics do. Recommendation: (a).

**B3. Home of `AllocErr`.** L-vec-7, L-str-8, L-mem-10. Chosen in this pass: `std/mem`. Alternatives: `std/error` (cycle, B1), the prelude (next to `try_alloc_*`, no import needed by `std/vec`). Recommendation: the prelude if B1(a) is taken (it already hosts `Error`); otherwise `std/mem` and accept B2.

**B4. Tier of `Reader`/`Writer`, and the `IoSink` bridge.** L-io-4, L-io-1 (settled design). The requirements, `BufReader`, `BufWriter`, `SliceReader` need no OS but live in the Tier 3 `std/io`. Options: keep; split a Tier 2 `std/io` core from the hosted part; move `Writer` to a Tier 1 module. If `Writer` moves below `std/fmt`, the blanket `satisfy(W) FmtSink(W) where Writer(W)` becomes legal in the requirement's unit and `IoSink` can be dropped. Recommendation: keep for v1 (`IoSink` works); split only if embedded users ask.

**B5. Modules whose pure part is lower tier than catalogued.** L-time-6, L-path-1, L-cli-1, L-log-6, L-net-7, L-io-4. `std/time` (Duration, calendar), `std/path`, `std/cli` (parser), `std/log` (records, filters), `std/net` (addresses) are string/integer logic that needs at most an allocator. The files claim Tier 3 as catalogued and say what would move. Options: re-tier `std/path` to 2 (recommended in the file), split `time`/`net`/`cli`/`log` into core and hosted files, or keep. Recommendation: move `path` to Tier 2 now; keep the others in one file each, gating hosted items with `when`, and split only on demand.

**B6. Tier 1 modules that need the C library.** L-setjmp-3, L-math-2, L-hash-4. `std/setjmp` is Tier 1 but `<setjmp.h>` is outside C99 freestanding; `std/math` transcendental functions need libm and are not bit-reproducible across targets; constant-time comparison is best effort in portable C99. Options: `HAS_SETJMP` constant and an error when absent; a libsafec fdlibm-derived implementation for `math` (default) replaceable by libm; a libsafec C file with a compiler barrier for `ct_eq`. Recommendation: all three.

**B7. `IoErr` as the one hosted error type.** L-io-2, L-fs-1, L-net-6. The files share one `Copy` struct `{ kind, os }` (no allocation, composes with `?` across `io`, `fs`, `os`, `process`, `net`) instead of per-module errors (which would need `ErrFrom` between every pair, mostly illegal by H.3). Alternatives: a plain enum of kinds; an owned error with message. Recommendation: keep; confirm the kind set is complete enough to stay append-only.

**B8. Timeout representation (confirm).** L-time-1, L-process-2, L-sync-8, L-cli-4. Decided in the pass: `timeout_ms: u64` everywhere, `Duration` a struct in `std/time` with explicit conversions. Alternative: a `ToMillis` requirement satisfied by `u64` and `Duration`, so `sleep` and every timeout accept both (needs a prelude change). Recommendation: keep the pass's choice; revisit only if the prelude moves to `Duration`.

**B9. Path parameters: `str` or `Path`.** L-fs-2, L-io-6, L-path-3. `io.read_file`, `fs`, `process` take `str`; `std/path` produces `PathBuf.as_str()`. With no overloading a `Path`-typed API needs different names. Recommendation: `str` in v1 (as written); typed paths later.

**B10. Hash keys and seeding.** L-hash-3, L-map-6, L-map-5, L-dyn-1, L-json-5, L-hash-5, L-hash-6. `Hash.hash` is unkeyed, so a `Map` is not HashDoS-resistant; `Map` iteration order is language Q17 (open), which also fixes `DynMap` and `json.stringify` order; there are no `Hash` satisfactions for `Option`, tuples, slices (A4). Options: keep `Hash` unkeyed and let `Map.new_keyed(k0, k1)` post-mix with a per-map SipHash key; or a `HashInto` requirement taking a `Hasher`. For Q17: (A) insertion order (recommended in `map.md` and `dyn.md`, round-trips JSON), or unspecified. Recommendation: unkeyed `Hash` plus keyed `Map`; insertion order. Compile-time code always sees insertion order (Q168), whatever is decided for run-time code.

**B11. Cancellation policy for blocking I/O.** L-io-3, L-os-7, L-fs-4, L-net-4, L-process-3, L-test-7. A portable C99 lowering cannot interrupt `fread`; `concurrency.md` §4 lets "documented cancellable" I/O return `Cancelled` but names none. The files make `io` non-cancellable, make pipes, sockets, `Signals.wait`, `Child.wait` cancellable through the OS binding's wake object, and resolve on a helper thread. Options: this split; nothing cancellable; flag-check before blocking only. Recommendation: this split, and a statement in `concurrency.md` §4 that the OS binding of `os.md` §9.2 defines which operations are cancellation points.

**B12. Ownership of the OS binding contract.** L-os-2 (settled constants), A23. `os.md` §9.2 defines `safec_os.h`, `SC_OS_ABI`, the status codes, the capability macros, the wake-object cancellation rule and the buffer protocol for five modules; `concurrency.md` §7 defines the thread binding the same way. Options: keep it in `os.md`; promote it to a section of `modules-and-tooling.md` §5 next to the thread binding. Recommendation: promote when the user approves the Candidate modules; until then `os.md` is the single statement.

**B13. Text encodings at the OS boundary.** L-os-3, L-fs-3, L-os-4, L-os-8, L-os-7. Paths, arguments and environment are bytes on POSIX and UTF-16 on Windows; the files choose WTF-8 at the SafeC boundary (lone surrogates survive, other invalid input is `InvalidInput`), make `env_set`/`env_remove` `unsafe`, remove `Signal.Child` from the public set (recommended, not yet applied), and poll at 10 ms in the `stdc` profile. Options: as written, or an `OsStr` type, or lossy conversion. Recommendation: as written; apply the `Signal.Child` removal when `process` is approved.

**B14. Where `FromDyn` and the derive helpers live.** L-derive-5, L-derive-9, L-derive-8. `FromDyn` is declared in `std/derive` because `std/dyn` has none; it belongs next to `IntoDyn`. `derive_dyn` traps for a `u64` above `2^63 − 1`; a fallible `try_into_dyn` is a `std/dyn` decision. Recommendation: move `FromDyn` to `std/dyn`; add `try_into_dyn`; no `derive_json`.

**B15. Derived laws are tested, not proved.** L-derive-2, L-derive-3, L-derive-4, L-derive-7. `derive_eq`/`derive_hash` laws are `by test(sample(256))`, so `--require=proved` rejects a program that derives them; owner fields make derived `equals` fail (A5); generic parameters are constrained conservatively; `Ord`, `Default`, `Clone` are not derivable. Options: larger or per-law domains; proof generation for integer structs in `std/induct`; `uses_param` in `std/meta`. Recommendation: `by test` now, `uses_param` soon, `derive_ord` with `std/slice` sorting.

**B16. A numeric module (`std/num`) and parsing.** L-math-5, L-math-4, L-math-1, L-str-10, L-slice-5. Checked/saturating/wrapping arithmetic, `abs_diff`, `gcd`, bit counting, saturating float-to-int conversions and number parsing (`atoi`, `strtol`) have no home; `std/cli` has its own integer parser. Recommendation: add a Tier 1 `std/num` (and a `parse_int`/`parse_float` in it); keep `f`-suffix twins in `std/math` meanwhile.

**B17. `Clone` and `Weak`.** L-mem-8, L-mem-9, L-vec-6. No prelude `Clone` requirement exists, so `clone` is inherent on `Rc`/`Arc`/`String`, `Vec` has no copy for non-`Copy` elements, and there is no `Weak` (cycles leak). Recommendation: leave `clone` inherent for v1; add `Weak` later; revisit `Clone` with A5.

**B18. Unicode.** L-str-9, L-utf8-1, L-utf8-2, L-utf8-4. No whitespace/case mapping beyond ASCII, no normalisation, no `char` classification. Options: a `std/unicode` with tables; extend `std/utf8`. Recommendation: defer; keep `std/str` ASCII/C-locale.

**B19. Test runner defaults.** L-test-1 resolved (Q158): per-test child processes are the default where `HAS_PROCESS`, `--no-isolate` forces in-process, there is no `longjmp` in any mode. Still open: L-test-7, L-test-8: no output capture, no `--deep`; the per-test limit is the optional `--test-timeout` of isolated mode.

---

## C. Per-module API choices

Each entry gives the ids; the options and recommendations are in the cited file.

**C1. `std/io`.** L-io-2 (shape of `IoErr`: keep the plain struct), L-io-5 (`println` ignores failures, `try_println` and `write_fmt` report them: keep), L-io-7 (add a `lines()` iterator once `String` is final), L-io-6 (see B9).

**C2. `std/fmt`.** L-fmt-1 (no `printf`-like call: ship the builder style now, add a checked template macro `fn @` with `std/derive`/`std/meta`), L-fmt-6 (the shortest-digit rule and the `1e-5`/`1e16` notation thresholds are chosen in this file, not derived from the language; if kept, name Ryu/Grisu with exact fallback), L-fmt-5 (trait-object sink for v1; see A19).

**C3. `std/vec`, `std/slice`.** L-vec-1 (index type `usize` only: keep), L-vec-5 and L-slice-5 (higher-order and search operations live in `std/slice`, `retain`/`dedup`/`concat` deferred), L-vec-8 (`swap_at` versus `swap`: allow `swap` if methods may reuse prelude names), L-slice-2 (shared comparators only; settle literal-passing in `language.md` §7.6), L-slice-3 (sort order of equal elements unspecified; use the stable forms), L-slice-4 (postconditions of in-place algorithms as per-type laws), L-slice-6 (iterators yield `slice(a, T)` values).

**C4. `std/str`, `std/utf8`.** L-str-1 (import alias `text` because `str` is a prelude name: keep), L-str-2 (`CStr.from_lit` literal rule or `fn @cstr`: macro for literals, `from_bytes_with_nul` for the rest), L-str-5 (`Index(String)` added, `IndexMut` not), L-str-6 (`Hash(String)`/`Format(String)` placement, with A4), L-utf8-1 (`from_bytes_unchecked` is safe, name suggests otherwise: keep, document), L-utf8-2 (`Utf8Chars` is `Copy`: keep), L-utf8-4 (maximal-subpart U+FFFD rule: keep), L-utf8-3/5 (see A27).

**C5. `std/map`.** L-map-4 (borrowed-key `Index` needs lifetimes in the key argument: use `find`/`contains` for non-`Copy` keys), L-map-7 (add `shrink_to_fit`), L-map-5 (Q17, see B10).

**C6. `std/mem`, `std/cell`.** L-mem-5 (`Arena` `Send` yes, `Sync` no), L-mem-6 (reject over-aligned `T`), L-cell-3 (fixed trap texts), L-cell-5 (`Cell(T)` `Zeroable` when `T` is), L-cell-6 (recorded for the `concurrency.md` §3 table).

**C7. `std/sync`.** L-sync-3 (resolved, Q162: no weak form in v1), L-sync-5 (specify writer preference, non-reentrant reads), L-sync-6 (missing primitives: `Condvar` is the main gap for code ported from C; needs a binding operation and a new ABI version, see A9), plus the `lock_nc` caller obligation (no cancellable wait while holding such a guard) which the library cannot check.

**C8. `std/time`.** L-time-1 (struct `Duration`: keep, see B8), L-time-2 (named `checked_*`/`sat_*` instead of operators: keep), L-time-3 (normalise leap second `:60` to `:59`), L-time-4 (suspend time not guaranteed), L-time-5 (`Ticker` deferred), L-time-7 (no time zone database).

**C9. `std/os`.** L-os-4 (`env_set`/`env_remove` `unsafe`, see B13), L-os-9 (`OsEntropy` placement: here), L-os-7, L-os-8 (see B13).

**C10. `std/fs`.** L-fs-2 (see B9), L-fs-4 (`copy`/`remove_dir_all` stop between entries on cancellation), L-fs-5 (temporary files deferred), L-fs-6 (`walk_dir`/glob deferred), L-fs-7 (`SystemTime` in `Metadata`), L-fs-8 (`File.flush` exists only for `Writer`).

**C11. `std/net`.** L-net-2 (IPv6 `V6ONLY` on, `ListenOpts` later), L-net-4 (bounded resolver helper pool), L-net-5 (more socket options deferred), L-net-8 (Unix sockets and a `Listener`/`Stream` requirement pair deferred).

**C12. `std/process`.** L-process-1 (`Drop` of a `Child` detaches, plus an `unwaited_child` lint), L-process-4 (`output_max`), L-process-5 (reject batch-file metacharacters on Windows), L-process-6 (process groups deferred), L-process-7 (two-task pattern for stdout/stderr).

**C13. `std/cli`.** L-cli-2 (derive-style interface deferred: needs field attributes), L-cli-3 (no environment fallback), L-cli-5 (no help wrapping), L-cli-6 (unknown name in `Matches.flag` traps), L-cli-7 (`ErrFrom(AppErr, CliErr)` boilerplate; a derive could write it).

**C14. `std/log`.** L-log-1 (macros for call-site capture, with A18), L-log-3 (re-entrancy documented, not prevented), L-log-4 (default `Warn`-and-above to standard error before `init`), L-log-5 (once-only global logger), L-log-7 (closed `Value`), L-log-8 (timestamp at `emit`), L-log-9 (out-of-memory: drop-and-count recommended instead of trap).

**C15. `std/test`, `std/assert`.** L-assert-6 (`assert_eq` on text needs a function: `std/str` could offer a borrowed `equals`, with A4), L-test-6 (settled: disjoint names), plus B19.

**C16. `std/hash`, `std/rand`, `std/encoding`.** L-hash-4 (constant-time best effort, see B6), L-hash-6 (`mix64(0) == 0` kept for consistency with `std/rand`), L-rand-2 (generators are `Copy`; `split()` is the supported fork), L-rand-3 (two algorithms in v1), L-rand-4 (store `stream`, compute `inc` each step), L-rand-5 (conformance vectors to verify), L-rand-6 (no generic `range(T)`: other widths are casts of `below_u64`/`range_i64`; needs an integer-width requirement, with B16), L-encoding-1 (prefixed names), L-encoding-2 (allocating conveniences in `std/str`/`std/vec`), L-encoding-3 (strict Base64 decoder), L-encoding-4 (`*_str` encoder forms), L-encoding-6 (varint and byte cursors deferred).

**C17. `std/math`.** L-math-1 (`f`-suffix twins versus a `Float` requirement), L-math-3 (make prelude `f64.max`/`min` agree on signed zero), L-math-2 and L-math-4, L-math-5 (see B6 and B16).

**C18. `std/json`, `std/dyn`.** L-json-2 (`stringify` traps, `try_stringify` provided), L-json-3 (integers beyond `i64` become `Float`), L-json-4 (duplicate keys: last wins at the first position), L-json-6 (`ParseOpts` grows `max_bytes` later), L-dyn-2 (`Str` keys only for `DynMap`), L-dyn-4 (`str_copy` for borrowed text), L-dyn-5 (`==` across tags is `false`, `Null` comparable), L-dyn-6 (`PartialEq(Dyn)` structural, not `Eq`), L-dyn-7 (`Int` and `Float` promote), L-dyn-8 (`Dyn` is not `Send`).

**C19. `std/path`.** L-path-2 (native flavour only in v1), L-path-4 (`relative_to` deferred), L-path-5 (keep `dirname`/`basename` beside `parent`/`file_name`), L-path-6 (no case folding), L-path-7 (`target.Os` is enough; no addition).

**C20. `std/meta`, `std/derive`, `std/induct`, `std/target`.** L-meta-5 (reflection coverage: structs and enums only), L-meta-6 (abstract `T` in a generic body is an error), L-derive-6 (one derive call per requirement, no attribute syntax), L-derive-7 (`derive_ord` later), L-induct-2 (predecessor-form unsigned induction), L-induct-3 and L-induct-5 (tagged-union and further patterns on demand), L-target-5 (keep sixteen `HAS_*` booleans rather than one set), L-target-7 (`Os.Freestanding`, `Arch.Arm` is AArch32).

**C21. `std/setjmp`, `std/error`.** L-setjmp-5 (`longjmp` out of a `scope` or across `Drop` frames is the caller's responsibility), L-error-3 (`with_cause` on an object that has a cause: append at the end of the chain, not replace), L-error-6 (use alias `err`, since `error` is the compile-time function), L-error-5 (module of `errno`, see A26).

---

## Counts

Group A: 27 entries. Group B: 19 entries. Group C: 21 entries (each covering one module or a cluster of modules). Settled-in-pass table: 12 rows. Every one of the 237 `L-<module>-<n>` ids of the module files appears in this file (in the table above or in an entry), so nothing is left only in a module file. A total of 67 entries need a decision (27 + 19 + 21).

## The decisions to make first

All group A items are decided and applied (Q137–Q163; see the status line under A). The decisions that remain are in groups B and C, in this order:

1. **B1 (move `Error` into the prelude; break the `error`/`str`/`fmt` cycle).** Unavoidable once any Tier 1 module wants `Error`.
2. **B2 and B3 (`Atomic`/`Arc` tier and the home of `AllocErr`).** Decides whether Tier 2 collections can avoid Tier 3 dependencies.
3. **B12 (ownership of the OS binding contract).** `std/os`, `std/test` and every hosted module build on it; the target-configuration options themselves were settled by A23 (Q158).
4. **B4, B5 and B6 (tier of `Reader`/`Writer`, modules whose pure part is lower tier, Tier 1 modules that need the C library).** Fix the tier table of `spec/stdlib.md`.
5. **B7 and B9 (`IoErr` as the one hosted error type; `str` or `Path` parameters).** Shape of every hosted API.
6. **B11 (cancellation policy for blocking I/O) and B10 (hash seeding and `Map` order, Q17).** The two behavioural contracts that user programs will start to depend on first.
7. **B13 to B18 (text encodings at the OS boundary, derive helper homes, derived-law testing, `std/num`, `Clone`/`Weak`, Unicode).** Cross-module choices that gate several C entries.
8. **C1 to C21.** Per-module API choices; most are "keep" recommendations that only need confirming.

**C-deferred (from A28).** `SliceKey(K, E)` requirement and `_slice` lookup methods on `Map`/`Set` for slice-keyed maps (`Vec(u8)` keys looked up by `[]u8`), symmetric to `StrKey` (Q163).
