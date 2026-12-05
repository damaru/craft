# Group B decisions (spec/lib/OPEN-QUESTIONS.md), agreed with the designer session

Working log, started 2026-12-05. Same process as `DECISIONS-A.md`: one question at a time with the designer session, applied to the spec in batches afterwards; "Applied" names the Annex A row (Q169 onward) or "library only" when no language document changes.

## B1. `std/error` / `std/str` / `std/fmt` cycle — decided (b). Applied: Q169.

- `Error` stays a library requirement (not prelude): no language mechanism uses it (`?` uses prelude `ErrFrom`, Q126), and reserving `Error` under Q86 would forbid the most common user enum name.
- `std/error` (Tier 1, no imports): only `requirement Error(T) { fn message(a: lifetime, self: ref(a, T)) -> str(a); }` and the satisfactions only it can write (`Error(Cancelled)` per Q142, other prelude/primitive-headed types).
- New Tier 2 unit `std/errobj`: `ErrObj` (`new`, `new_at`, `with_cause`), the call-site front-end renamed `errobj.here` (no re-exports exist), `satisfy Error(ErrObj)`, `satisfy(E) ErrFrom(own(ErrObj), E) where Error(E)`. Imports `std/error`, `std/str`, `std/meta`.
- Each module satisfies `Error` for its own error types by head type (H.3 place 2) importing only `std/error`; resulting graph acyclic: error ← fmt ← str/vec/utf8 ← errobj.
- Confirmed after the correction (Error has only `message`): `std/error` depends on nothing beyond the prelude's `str`; `ErrObj.cause` is a plain `Option(own(ErrObj))` field inside `std/errobj`; `dyn_ref(_, Error)` remains possible (object-safe, Q154) but nothing requires it.
- Overlap note: no `ErrFrom(own(ErrObj), X)` other than the generic one (H.2 ignores `where`; H.3 places it in errobj anyway). Identity `?` on `Result(_, own(ErrObj))` needs no `ErrFrom`: Q126 converts only when `F` differs from `E`, a type comparison made before satisfaction lookup (state this explicitly in Q126/errors.md §2.2).
- Edits: error.md split into error.md (Tier 1) + errobj.md (Tier 2); errors.md §3/§4 (`ErrObj` home); modules-and-tooling.md §2 (two rows); language.md Q126/Q129/Q138/Q153 references and `error.here` → `errobj.here`, Q126 "F≠E checked before lookup"; stdlib.md catalogue/tiers; str/fmt/utf8/vec.md import notes; resolve L-error-1, L-str-7, L-fmt-2, L-vec-7; Q169 row.

## B2 + B3. Atomics, allocating types and `AllocErr` — decided B2(a) with two modules, B3(ii). Applied: Q170.

- The prelude allocation builtins stay unchanged; their failure behaviour was already decided in §13.1:
  - `try_box(v) -> Result(own(T), T)` and `gc.try_new(v) -> Result(gc(T), T)` give the value back;
  - `try_box_zeroed(T) -> Option(own(T))` has no value to give back.
- Library convention, the same principle:
  - operations that have a value to give back return `Result(_, T)` with that value (`Vec.try_push`, `Map.try_insert`, `Arena.try_alloc`, `Rc/Arc.try_new`);
  - type-form operations return `Option` (`Arena.try_alloc_slice`);
  - operations with no value use `AllocErr` (`try_reserve`, `try_with_capacity`, `String.try_push_str`, `String.try_from_str`).
  Checked 2026-12-05: vec.md, str.md, map.md and mem.md already follow this split.
- **`AllocErr` (B3(ii)):** a library type in `std/mem`, not in the prelude, because no builtin returns it. It is a `Copy` struct carrying `size: usize`, the request that failed. `satisfy Error(AllocErr)` is written in `std/mem`, which imports only `std/error`.
- **`std/mem` stays Tier 1,** reduced to the slice helpers (`copy`, `fill`, `zero`) plus `AllocErr`.
- **New Tier 1 `std/atomic`:** `Atomic(T)`, `Ordering` and `is_lock_free()`. It is always available: a binding without native atomics implements `sc_atomicN_*` with a lock (§7.6), and under `single` they are plain loads and stores. `HAS_LOCK_FREE_ATOMIC64` is added to the A23 capability table as information only, not as a gate. Using it links the thread binding; `single` is always there. stdlib.md's Tier 1 definition gains a note: "no OS, no allocator; the thread binding's atomics are plain libsafec C".
- **`std/sync`** keeps `Mutex`, `RwLock` and `Channel`, and imports `std/atomic`. The compiler-known constant constructor `Atomic.new` changes its home unit (concurrency.md §5.3, §5.6; wording of Q143, Q144 and Q155).
- **New Tier 2 `std/rc`:** `Rc`, `Arc`, and later `Weak`. Imports `std/atomic`, `std/mem` and `std/error`.
  - The `Arc` count is `Atomic(usize)`, not `u64`.
  - The heap block carries a strong and a weak count from the start. `T` is dropped when strong reaches 0, and the block is freed when weak reaches 0, with all strong handles together counting as one weak. This layout is internal, not ABI, and makes `Weak` (B17) a purely additive change.
- **New Tier 2 `std/arena`:** `Arena`.
- **Group C, new item:** a freestanding arena over a caller buffer (`Arena.over(buf: slice_mut(a, u8)) -> Arena(a)`, Tier 1 candidate).
- **Edits:**
  - mem.md splits into mem.md (Tier 1), rc.md and arena.md (both Tier 2);
  - new atomic.md;
  - sync.md;
  - concurrency.md §5.3, §5.6;
  - stdlib.md (catalogue, tiers, Tier 1 note);
  - modules-and-tooling.md §2;
  - language.md home references (Q143, Q144, Q155);
  - the A23 capability table;
  - OPEN-QUESTIONS group C entry;
  - resolve L-mem-1, L-mem-2, L-mem-10, L-sync-2, L-vec-7, L-str-8;
  - Q170 row.

## B4 + B5. Tiers of `Reader`/`Writer` and of hosted modules' pure parts — decided (designer's proposal): binding-backed items + Tier 1 `std/rw`. Applied: Q171.

- **Tiers measure SafeC-level needs only:** Tier 1 means no allocator; Tier 2 means it uses the allocator. There is no Tier 3 any more. Every module has exactly one tier.
- **Binding-backed items:** a function that transitively calls a libsafec binding family (`sc_os_*`, `sc_fs_*`, `sc_net_*`, `sc_time_*`, `sc_proc_*`) is binding-backed. This does not change its module's tier.
  - Each unit's interface records, per function, the binding families it uses transitively, from the call graph plus imported interfaces. Generics are summarised at instantiation, and taking a function's address counts as using it.
- **E214 is redefined** as "use of a binding-backed item whose binding is not selected". It is reported at the call site and names the item and the option. Importing a module is never E214, so a freestanding target can import `std/cli` for the parser.
- **Link:** when a family's binding is not selected, the link step adds libsafec's `none` stub for it. The stub's functions trap with "binding not selected"; checked code can never reach them. "Linked = selected ∩ used" (Q158) now uses the per-item summaries. `HAS_*` is unchanged.
- **Why not per-item tiers via `when`:** interfaces would vary with the configuration, C links whole object files (dead-stripping is not guaranteed), and imports cannot be gated.
- **B5, no file splits:**

  | Module | Tier | Binding-backed items |
  |---|---|---|
  | `std/time` | 1 | `Instant.now`, `SystemTime.now` |
  | `std/path` | 2 | none; filesystem-touching items (`canonicalize`, `exists`) move to `std/fs` |
  | `std/cli` | 2 | `parse_or_exit` |
  | `std/log` | 2, or 1 if records and filters don't allocate | the stderr sink |
  | `std/net` | 1 or 2 by allocation | sockets |
  | `std/os`, `std/fs`, `std/process` | by allocation | all items |

- **B4: new Tier 1 `std/rw`** (imports only `std/error`) holds `Reader`, `Writer`, `IoErr`/`IoErrKind` (the os.md §9.2 mapping table moves here as pure data), `SliceReader`, and `SliceWriter` (replaces `SliceSink`; a full buffer is an `IoErrKind`).
- **`FmtSink` and `IoSink` are dropped.** A blanket `FmtSink(W) where Writer(W)` would overlap every other `FmtSink` satisfaction (H.2), which would make `FmtSink` just an alias of `Writer`.
  - `std/fmt` imports `std/rw` and formats into any `W` with `Writer(W)`. `fmt.write -> Result(void, FmtErr)`, with `FmtErr.Sink(IoErr)`, plus `FmtErr.Full` if useful.
  - `String` satisfies `Writer`; allocation failure maps to `IoErrKind.OutOfMemory`.
- **`std/io`** becomes Tier 2: `BufReader`/`BufWriter` plus the binding-backed stdin, stdout, stderr, `read_file` and `print*` (Q167).
- **Import graph:** `rw` → `error`; `fmt` → `rw`, `error`; `str` → `fmt`, `rw`, `mem`, `error`.
- **Checks before applying:** `assert.fail_eq` (Q160) uses `SliceWriter`. Rewrite any Annex A text that names `FmtSink`; for example, the Q154 example becomes `dyn_mut(a, Writer)`.
- **Edits:**
  - language.md: Q158 amendment, E214 table text, Q171 row;
  - modules-and-tooling.md §2 and §5 (module rows, interface binding summaries, link stubs);
  - stdlib.md: two tiers plus binding-backed markers;
  - new rw.md;
  - fmt.md and io.md: drop `FmtSink` and `IoSink`;
  - fs items move from path.md to fs.md;
  - time, cli, log and net module files: binding-backed markers;
  - assert.md;
  - resolve L-io-4, L-io-1, L-time-6, L-path-1, L-cli-1, L-log-6, L-net-7.
- **Fallback (not taken):** split files for time and net, with path at Tier 2.

## B6. Tier 1 modules that need the C library — decided. Applied: Q172.

- **Q171 generalised from binding families to capabilities.** Each interface's per-function summary records the capabilities a function needs. There are two kinds:
  - binding families (`sc_os_*`, `sc_net_*`, …), which get the `none` stub at link;
  - target C-library capabilities declared in the A23 target file (`c_setjmp`, `c_stdio`, …), which have no stub.
  Using an item whose capability is absent is E214 at the use. `HAS_*` reports both kinds.
- **Math:** the default `--math-binding=fdlibm` uses bundled, plain C99 fdlibm/msun code that gives identical results on every target. `system` uses the platform libm. The choice is recorded in the configuration hash, and math is never E214. The exact IEEE operations (`sqrt`, `fabs`, `floor`, `ceil`, `fmin`/`fmax`, `copysign`, classification) are the same under both bindings. libsafec is built with one function per object file, so archives pull in only what is used. math.md gains two caveats:
  - reproducibility relies on §4.1/Q72 (`FP_CONTRACT OFF`, `FLT_EVAL_METHOD == 0`), which is already pinned;
  - laws never depend on reproducibility, because floats are excluded from `by test` and proofs.
- **setjmp:** a target capability `c_setjmp` with no stub. `<setjmp.h>` is included only in the C output of units that use it. A use without the capability is E214, and it propagates through the summaries. The capability is true by default on hosted presets and on newlib/picolibc; target files say false where needed. `std/setjmp` stays Tier 1.
- **`ct_eq`:**
  - semantics are `==`, and lengths are public: unequal lengths return false immediately;
  - libsafec must use no data-dependent branch, early exit or table lookup, put the function in its own translation unit excluded from LTO, and use an optimisation barrier or a `volatile` accumulator;
  - the build report lists "constant time: best effort";
  - nothing is promised about timing.
- **Gap:** `<string.h>` is not freestanding, but C compilers emit `memcpy`, `memmove`, `memset` and `memcmp` themselves. libsafec ships freestanding implementations, used unless the target file says the toolchain provides them. Stated in §0.3 and modules-and-tooling.md §5.
- **Gap:** the trap routine (§14.4, Q160) uses `fwrite`/`abort`. It now calls `sc_platform_trap(const uint8_t *msg, size_t len)` and then `sc_platform_abort()`. The OS binding provides these on hosted targets; on freestanding targets the user or BSP provides them, and a missing one is a documented link error.
- **Edits:**
  - language.md: §0.3, §14.4 trap hook, Q171 capability wording, Q172 row;
  - modules-and-tooling.md §5: `--math-binding`, target-file capability fields, mem* and trap hook, one function per object;
  - math.md, setjmp.md, hash.md;
  - resolve L-setjmp-3, L-math-2, L-hash-4.

## Q172 addendum: floating-point flags in the build driver — decided. Applied: Q172.

- **Pragma:** the lowering keeps `#pragma STDC FP_CONTRACT OFF`. GCC ignores it, and Clang's C default contracts within a statement.
- **Flags per compiler family**, recorded in the configuration hash:
  - GCC and Clang: `-ffp-contract=off`;
  - MSVC: `/fp:precise` without `/fp:contract` (check the version), or `/fp:strict` if that is the only reliable option. Verify this when writing the table.
- **Refuse options that break IEEE semantics:** the driver rejects `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` and `/fp:fast` with a build error that names the option and §4.1. They break language semantics (for example `NaN != NaN` and the Q140 float `PartialEq`), not just reproducibility.
- **Unknown C compiler:** warning in the build report: "floating-point contraction not controlled: results may differ from the IEEE semantics of §4.1".

## B7 + B8. `IoErr` and timeouts — decided. Applied: Q173.

- **`IoErr`** stays one `Copy` struct `{ kind: IoErrKind, os: i32 }` in `std/rw`, the single `?` path across io, fs, os, process and net. `NetErr` keeps its explicit `to_io()`. `os` holds the platform code's 32-bit pattern, so `as u32` recovers Windows `DWORD`/`HRESULT` values.
- **New language item pragma `pragma(non_exhaustive)`,** written before an `enum` declaration:
  - outside the declaring unit, a `match` without `default` is a new error that names the pragma;
  - inside the declaring unit, exhaustive matches are allowed;
  - constructing variants and equality tests are unaffected.
  It applies to `IoErrKind`, `FmtErr`, `Utf8ErrKind`, `log.Level` and future library kind enums.
- **Library policy** (rw.md and README conventions): kinds may be added; they may never be renamed, removed or renumbered, because numbering is part of the contract (`E.from_int`/`as`, §4.3b).
- **B8: keep `timeout_ms: u64`.** Pinned everywhere:
  1. a timeout of 0 means poll and never means infinite;
  2. no-timeout is a separate operation (`recv`/`recv_timeout`, `wait`/`wait_timeout`); `u64::MAX` is never advertised as "forever";
  3. the bridge from `Duration` is `as_ms_ceil()`, which rounds up and saturates; it is documented in time.md and referenced from each module's timeout documentation.
  Checked 2026-12-05: no lib spec currently gives 0 or MAX a special "forever" meaning; still verify the wording when applying.
- **Edits:**
  - language.md: §3.1 item pragmas (`non_exhaustive`), §8.4 match rule, new error code, Q173 row, Q111 pragma list;
  - grammar.md: pragma name list comment;
  - rw.md (append-only policy, `os` field note); README conventions;
  - fmt.md, utf8.md, log.md: mark their kind enums;
  - time.md (bridge); sync.md, process.md, net.md (0 = poll, separate no-timeout operations);
  - resolve L-io-2, L-fs-1, L-net-6, L-time-1, L-process-2, L-sync-8, L-cli-4.

## B9 + B13. Path parameters and OS text encodings — decided. Applied: Q174.

- **B9, path parameters:** fs, io and process take `str` in v1. `AsPath` comes later and goes to group C as C23. When it does come, it is a determining requirement in `std/path`, or in a Tier 1 path-core.
  - The later change is source-compatible for calls, because `P = str` is inferred.
  - It breaks code that uses an fs function as a value (`const f = fs.remove;`). That is rare and accepted.
- **B13, as written:**
  - WTF-8 at the Windows boundary, with Q161's generalized input rule;
  - `Signal.Child` removed, because `std/process` owns child reaping;
  - no `OsStr`. `str` already carries arbitrary bytes; lossy conversion is the user's choice, through `std/utf8`.
- **Environment, an immutable snapshot:**
  - `sc_os_init` (Q148) snapshots the environment once, as WTF-8 on Windows.
  - `os.env_get(name) -> Option(str(static))` borrows from the snapshot, and `os.env_vars()` iterates over it. No lock, no allocation per call, no race.
  - There is no `env_set` or `env_remove` in the safe API. A child's environment is set through `Command.env`, `Command.env_remove` and `Command.env_clear`, which build an explicit environment block; the binding never calls `setenv`.
  - Escape hatch: `unsafe os.c_setenv` and `os.c_unsetenv`, for C libraries that read `getenv`. They are invisible to `env_get` and race with C `getenv`.
  - time.md gets a note that libc `localtime`/`tzset` read `TZ` from the C environment. That agrees with the snapshot unless the `unsafe` escape hatch is used.
- **`poll_interval_ms`:** a new target-file field, default 10, in the configuration hash. It is used by the stdc profile's signal polling and by the Q144 cancellation fallback, replacing "at most 50 ms".
- **Edits:**
  - os.md: snapshot, `env_get`, `c_setenv`/`c_unsetenv`, `poll_interval_ms`;
  - process.md: `Command` env builder;
  - concurrency.md §7.4 and os.md §9.2: fallback slice uses `poll_interval_ms`;
  - modules-and-tooling.md §5: target field;
  - time.md: TZ note;
  - OPEN-QUESTIONS: add C23;
  - resolve L-fs-2, L-io-6, L-path-3, L-os-3, L-os-4, L-os-7, L-os-8, L-fs-3;
  - Q174 row.

## B10 + B11. Hashing, `Map` order (Q17) and I/O cancellation — decided. Applied: Q175 (resolves Q17).

### Iteration order (Q17)

- **Insertion order (A)** for `Map`, `Set`, `DynMap` and `json.stringify`. The random seed therefore affects only timing, never observable output.
- **Equality ignores order:** maps with the same entries are equal under Q140 `PartialEq`/`Eq`.
- **No `Hash` for `Map`/`Set` in v1.**
- **Removal:**
  - `remove` keeps the order: a tombstone, compacted on growth or when tombstones exceed half the entries;
  - an explicitly named `swap_remove(&k)` is O(1) and does not keep the order.

### Streaming `Hash` with keying inside `Hasher`

```
requirement Hasher(H: type) { fn keyed(k0: u64, k1: u64) -> H; fn write(self: mut(H), bytes: []u8); fn finish(self: ref(H)) -> u64; }
requirement Hash(T: type) where Eq(T) { fn hash(H: type, x: ref(T), h: mut(H)) where Hasher(H); }
```

- **Map type:** `HashMap(K, V, H) where Hash(K), Hasher(H)` stores `(k0, k1)` and builds `H.keyed(k0, k1)` for each operation. `type Map(K: type, V: type) = HashMap(K, V, SipHash13);` makes `Map.new()` work through the alias. `HashMap.with_key(k0, k1)` and `with_hasher` are the explicit forms; `Set` follows the same pattern.
- **Language gaps found (2026-12-05), to be stated in Q175:**
  - (1) Grammar has generic type aliases, but language.md never says that a `type` alias is transparent, or that associated-function lookup goes through an alias (`Map.new()` resolving to `HashMap(K, V, SipHash13).new`). State both in §6.5/§6.7.
  - (2) rules.md B.3 does not say that a requirement operation's signature may declare its own type parameters and `where` clause (monomorphised per H). Add one sentence. Such an operation is not object-safe (Q154).
- **`derive_hash`** emits `hash(H, x, h)` that writes the fields in order (Q152 splices).
- **`StrKey` law (Q163), restated:** std/hash provides a recording hasher `ByteLog`, and the law says the byte logs of `k` and of `k.as_str()` are equal. It is discharged `by test(sample(n))`. Because every `H` sees only `write` calls, equal byte logs imply equal hashes for every hasher; note this beside the law.
- **Prefix-free encodings:**
  - `str` and `[]T` write their length first, as u64 little-endian, then the contents;
  - `[N]T` writes its elements only;
  - tuples and structs write their fields in order;
  - enums, `Option` and `Result` write the variant index (u32), then the payload;
  - integers write fixed-width little-endian bytes;
  - `bool` writes 1 byte; `char` writes its u32.
- **Generic headless satisfactions** in std/hash for `Option`, `Result`, tuples, `[]T` and `[N]T` (place 1). `String` and `Vec` delegate to `str` and `[]T` (A24).
- **Seeding:**
  - Hosted targets take a per-process seed from `os.entropy` at first use, plus a per-map key from the seed and an atomic counter, mixed once.
  - Without the entropy capability, the seed is a fixed constant. The target-file hook `c_entropy`/`sc_platform_entropy(buf, len)` is used if provided; otherwise the build report says "hash maps unseeded: not HashDoS-resistant". Untrusted input then calls for `with_key`.
  - `FNV1a` remains a fast, unkeyed hasher, documented as not DoS-resistant.

### B11: I/O cancellation

- **concurrency.md §4** gets one sentence: the OS binding contract (os.md §9.2, which becomes normative) defines which operations are cancellation points, and every library function's documentation states whether it is one.
- **`net.resolve`:**
  - it needs a parallel thread binding; under `single` it is not cancellable, and the docs say so;
  - the number of concurrent helper threads is capped by a library constant; a call over the cap waits for a slot, and that wait is cancellable;
  - the helper never touches the caller's memory after cancellation; it writes into a binding-owned buffer, freed by whichever side finishes last.
- **stdin** through C stdio is not a cancellation point. A raw `io.stdin_raw()` read through the OS binding (pollable on POSIX) goes to group C as C24.

### Edits

- language.md:
  - Annex B Q17 removed;
  - §4.5 Map note;
  - §6.5/§6.7 type alias transparency and associated lookup through an alias;
  - Q175 row.
- rules.md B.3: generic requirement operations.
- hash.md: `Hasher.keyed`, streaming `Hash`, `ByteLog`, the `StrKey` law, prefix-free encodings, generic satisfactions, seeding, the `c_entropy` hook.
- map.md (HashMap/Map alias, order, `swap_remove`, equality, no `Hash`), dyn.md, json.md, derive.md, str.md, vec.md, net.md (resolve), io.md.
- concurrency.md §4.
- modules-and-tooling.md §5: the `c_entropy` field.
- OPEN-QUESTIONS: C24.
- Resolve L-hash-3, L-hash-5, L-hash-6, L-map-5, L-map-6, L-dyn-1, L-json-5, L-io-3, L-os-7, L-fs-4, L-net-4, L-process-3, L-test-7.

## B12. Ownership of the binding contracts — decided (c). Applied: Q176.

- **New normative `spec/bindings.md`**, added to Q115's list of companion documents. It holds every C-side contract that libsafec must provide:
  1. **Common conventions:**
     - `sc_`/`SC_` names; plain C99 using only `<stddef.h>`/`<stdint.h>`;
     - ABI markers and the freeze policy (Q144), with cross-binding marker references;
     - status-code conventions;
     - the capability table (binding families plus target C-library capabilities, Q172);
     - `none` stubs, linking rules, and the `sc_program_init` order (Q148).
  2. **Thread binding:** moved from concurrency.md §7, plus the Q144 hooks and `sc_thread_init`.
  3. **OS binding:**
     - families `sc_os_*`, `sc_fs_*`, `sc_proc_*`, `sc_net_*`, `sc_time_*`;
     - the error-kind table (pure data in std/rw, referenced from here);
     - the normative list of cancellation points (B11);
     - the wake-object pattern; strings, handles and WTF-8; the environment snapshot (Q174).
  4. **GC binding:** `sc_gc_init`, collected and traced allocation, thread registration. The semantics stay in §11.4.
  5. **Math binding:** fdlibm or system (Q172).
  6. **Platform hooks:** `sc_platform_trap`, `sc_platform_abort`, `sc_platform_entropy`, and the freestanding `mem*` functions.
- **concurrency.md:** keeps §1–§6 (semantics). §7 becomes a stub with a mapping table (§7.x → bindings.md §2.y), so old Q-row citations still resolve; the Q-rows themselves are not rewritten.
- **os.md:** keeps only the SafeC API and cites bindings.md §3.
- **modules-and-tooling.md §5:** keeps the target-file format and refers to bindings.md for capability names.

## B14. `IntoDyn`/`FromDyn` and `derive_dyn` — decided. Applied: Q177 (corrects dyn.md §2.3).

- **Premise correction:** `IntoDyn` is not in the prelude. dyn.md §2.3 and lib/dyn.md declare it in `std/dyn`, and dynamic-file desugaring reaches it through that unit. So `IntoDyn` and `FromDyn` both live in `std/dyn`. Fix any document that calls `IntoDyn` a prelude requirement.
- **dyn.md §2.3 contradiction, corrected:**
  - std/dyn satisfies `IntoDyn` for the builtin and std types it lists;
  - user types satisfy it in their own unit (H.3 place 2), usually through `derive_dyn`;
  - any other type is E505.
- **`FromDyn(T) { fn from_dyn(d: Dyn) -> Result(T, DynErr); }`.** `DynErr` is a `Copy` struct `{ kind: DynErrKind, field: str(static) }`, and `DynErrKind` is `pragma(non_exhaustive)` (Q173).
- **No `try_into_dyn`:** `IntoDyn` keeps its single operation.
  - `derive_dyn` emits a checked conversion for `u64`, `usize` and wider fields, never a bare `as`. On overflow it traps with a Q160 message naming the type, field and value. The docs tell users to convert untrusted u64s explicitly.
  - `FromDyn` for u64 returns `Err(DynErr { kind: OutOfRange, field })` on a negative value.
- **No `derive_json`:** json.md shows the two-line pattern of `derive_dyn` plus `json.parse`/`json.stringify`.
- **Edits:** dyn.md §2.3, lib/dyn.md, derive.md, json.md, Q177 row; resolve L-derive-5, L-derive-8, L-derive-9.

## B15. Derived laws — decided: generated per-type proofs. Applied: Q178.

- **Generated proofs.** `derive_eq` emits a concrete proof def per type, composed from the field types' laws (C.3 unfolds `equals` field by field, then conjunction). C.6 assumption tracking decides what `--require=proved` accepts. There is no new trusted mode and no parametric lemma, which would need higher-order quantification over fields (beyond Q151).
  - **All fields value types with proved laws:** the derived law is `proved`.
  - **A field whose law is only tested:** "proved assuming …(tested)". `--require=proved` rejects it, which is correct.
  - **Fields that need a drop or are owners:** C.5 excludes them, so the law stays `by test(sample(256))`.
  - **Generic types:** an abstract `T` counts as needing a drop (§9.8), so `by test` per instantiation. A generic proof under `where Copy(A)` comes later.
- **v1 scope:**
  - `derive_eq`'s reflexive, symmetric and transitive laws get generated proofs;
  - `derive_ord`'s laws stay `by test`; generated Ord proofs go to group C (C25);
  - `derive_hash` adds an Eq/Hash consistency law, `by test`: `equals(a, b)` implies equal `ByteLog`s, the property `HashMap` relies on.
- **Gaps found (2026-12-05), to be stated in Q178:**
  - (1) rules.md line 962 lets a generic law cite `R`'s laws as abstract hypotheses, but nothing says a proof may cite a requirement's law at a *concrete* type (`Eq.reflexive` at `i32`) through that type's satisfaction. Add: "a law of `R` for `X` with a satisfaction `R(X)` is usable as a lemma; the citation records that satisfaction's discharge in the citing law's assumption set (C.6)".
  - (2) No `and_intro`/`and_elim` (conjunction over `holds(a && b)`) exists in rules.md or std/induct. Add them to `prelude/laws.sc` or std/induct as proved lemmas, because generated proofs need them.
- **`meta.uses_param(T, P)`:** derive constrains only the parameters a field type mentions, at any depth, plus the type's own `where` (Q156, implied bounds).
- **`Clone`/`Default`:** there is no `Clone` requirement in the language (only library `clone` methods) and no `Default`; `Zeroable` covers zero-defaults. Recorded as "no `Clone`/`Default` requirement in v1", with group C item C27.
- **Edits:**
  - rules.md: B.3/C.6 concrete law citation; conjunction lemmas;
  - derive.md: generated proofs, consistency law, `uses_param`;
  - meta.md: `uses_param`;
  - hash.md: consistency law;
  - Q178 row;
  - resolve L-derive-2, L-derive-4, L-derive-7.

## B16. Integer helpers and parsing — decided. Applied: Q179.

- **Integer helpers as prelude methods on the primitive types.** §6.7 already allows prelude methods on primitives (no Q166 extension needed), written as intrinsic declarations `fn u32.checked_add(self: u32, b: u32) -> Option(u32);`. Both spellings work: `u32.checked_add(a, b)` and `a.checked_add(b)`. No names are reserved. Every integer type, including the `c_*` types (Q66), gets:
  - `checked_*`, `saturating_*` and `wrapping_*` for add, sub, mul, div, rem, neg, shl and shr (shift amounts are `u32`); `overflowing_*` is optional;
  - `abs`, `abs_diff` (unsigned result), `isqrt`, `pow` (traps on overflow) and `checked_pow`;
  - `count_ones`, `leading_zeros`, `trailing_zeros`, `rotate_left`/`rotate_right`, `swap_bytes`, `to_le`/`to_be`/`from_le`/`from_be`;
  - `MIN` and `MAX`: no associated `const`s exist (checked), so these are prelude functions `u32.min_value()`, or a decision to add associated consts. Decide this when applying; recommended: functions.
  - `gcd` on the unsigned types.
- **Checked conversions** (needed by Q177): `i64.checked_from(I: type, x: I) -> Option(i64) where Integer(I)`. No `Integer` requirement exists (checked), so Q179 adds a compiler-satisfied prelude requirement `Integer(T)` over the integer types (like `Copy`, user satisfaction forbidden).
- **`as`** between integer types wraps modulo 2ⁿ (Q83, §4.8, already stated); num.md says so.
- **New Tier 1 `std/num`:**
  - **Integer parsing:** one generic `parse_int(T: type, s: str) -> Result(T, ParseErr) where Integer(T)` and `parse_int_radix(T, s, radix)` for radix 2–36. Decimal only, optional sign (`-` for signed types, `+` allowed), no whitespace, no `_`, no `0x` in v1.
  - **Float parsing:** `parse_f64` and `parse_f32` accept decimal and exponent forms, plus `inf`, `infinity` and `nan` in any case; no hex floats. They are correctly rounded (Eisel–Lemire with a bounded big-decimal fallback, no allocation) and locale-free.
  - **`ParseErr`:** a `Copy` struct `{ kind: ParseErrKind, at: usize }`. `ParseErrKind` is non-exhaustive: `Empty`, `InvalidDigit`, `Overflow`, `Underflow`. `Error(ParseErr)` is satisfied in std/num.
  - **Round trip:** std/fmt prints floats shortest-round-trip (Ryu-like), with a cross-module law `parse_f64(format(x)) == x`, `by test`.
  - **Correction during audit:** the round trip is not a law, because laws exclude floats (`rules.md` C.5; B6/Q172: floats are excluded from `by test`); it is a documented guarantee checked by the conformance suite (`num.md` §6.3).
- **Group C:**
  - C26: generic numeric requirements (`CheckedArith(T)`), since H.5 lets generic code call only requirement operations;
  - C25: generated Ord proofs;
  - C27: a `Clone`/`Default` requirement.
- **Edits:**
  - language.md: §13.1 primitive-methods table, `Integer` requirement, MIN/MAX form, Q179 row;
  - generics.md §4: `Integer`;
  - new num.md;
  - math.md (integer helpers move out), cli.md (use `std/num`), fmt.md (shortest round-trip);
  - resolve L-math-5, L-math-4, L-math-1, L-str-10, L-slice-5.

## Q179 addendum: `MIN`/`MAX`.

- `u32.min_value()` and `u32.max_value()` (and the same for every integer type) are pure prelude intrinsics that the compiler folds. They are usable wherever a compile-time constant is: top-level `const`, array lengths, `when`, and G.5.1 type arguments. §6.4 / §3.2 currently say "compile-time constant expression" without admitting calls to folded intrinsics, so Q179 adds one line saying such calls are admitted.
- They are not allowed in `match` patterns, which take literals only; use a guard or an `if`.

## B17. `Clone` and `Weak` — decided. Applied: Q180.

- **`clone`** stays an inherent method in v1 (C27 covers a future requirement). An escape hatch: `fn Vec(T).clone_by(self: ref(Vec(T)), f: (ref(T)) -> T) -> Vec(T)`, so `v.clone_by(String.clone)` works for any `T`, and the same for `Map` if it is cheap.
- **`Weak` goes in v1,** in `std/rc`, on the Q170 two-count layout:
  - API: `Rc.downgrade`, `Weak.upgrade -> Option(Rc(T))`, `Weak.strong_count`, `Weak.clone`, `Weak.empty()` (no allocation, a sentinel; `upgrade` gives `None`), and the `Arc` counterparts `Arc.downgrade` / `ArcWeak`. All are associated functions mirroring `Rc`.
  - `ArcWeak.upgrade` increments the strong count only if it is non-zero, using a CAS loop with Acquire on success (matching the Release of the last strong drop), per Q162 `cas` semantics. Never `fetch_add`.
  - When the last strong handle is dropped, `T` is dropped. The block is freed when the weak count, including the one implicit weak held by all strong handles together, reaches 0. After `T` is dropped, `upgrade` returns `None`.
  - `Weak` is not `Send`/`Sync`. `ArcWeak` is `Send`/`Sync` exactly when `Arc(T)` is. Neither is `Copy`; both satisfy `Drop`.
  - Both join the Q162 interior-mutability list, because `upgrade`/`clone` write counts through `ref`.
- **Edits:** rc.md, vec.md and map.md (`clone_by`), the Q162 list wording, Q180 row; resolve L-mem-8, L-mem-9, L-vec-6.

## B18. Unicode — deferred to v2, with ASCII-explicit names now. Applied: library.

- **Rename** every unprefixed text function whose meaning would change under Unicode, so that a future `std/unicode` only adds names. Found: `str.trim`, `trim_start` and `trim_end` become `trim_ascii`, `trim_ascii_start` and `trim_ascii_end`. Check the remaining ones when applying, along with any prelude `char` methods (`is_ascii_*`). If prelude methods are renamed, give that a row.
- **L-utf8-1:** drop `from_bytes_unchecked`. Because `str` has no invariant (Q14), use `str.from_bytes(b: []u8) -> str(a)` (safe, no check) and `utf8.validate(b) -> Result(str(a), Utf8Err)` (checked).
- **L-utf8-2:** `Utf8Chars` and the slice iterators are structurally `Copy` (§9.8, no opt-out). utf8.md and slice.md document that `for c in it` iterates a copy and leaves `it` unchanged; to resume where you stopped, drive `it.next()` by hand.
  - Gap found: `for c in ^it` is not supported for an iterator value. §8.5 only uses `IntoIter(mut(a, C), _)` satisfactions, and no prelude satisfaction forwards `Iterator` through `mut`. Possible fix: a prelude `satisfy(a, I, T) Iterator(mut(a, I), T) where Iterator(I, T)` (headless, prelude place 1). Raise this in group C (C29) together with the `Copy` opt-out.
- **L-utf8-4:** U+FFFD replacement follows "substitution of maximal subparts" (Unicode §3.9): exactly one U+FFFD per maximal ill-formed subsequence.
- **Group C:**
  - C28: Unicode in v2 (tables, case mapping, normalisation);
  - C29: an opt-out of structural `Copy` (`pragma(no_copy)`), plus forwarding `Iterator` through `mut`.
- **Edits:** str.md (renames), utf8.md, slice.md; resolve L-str-9, L-utf8-1, L-utf8-2, L-utf8-4.

## Group B summary

| Entry | Row | Topic |
|---|---|---|
| B1 | Q169 | `Error` stays in std/error (Tier 1); `ErrObj` moves to std/errobj (Tier 2) |
| B2, B3 | Q170 | std/atomic (Tier 1), std/rc and std/arena (Tier 2); `AllocErr` in std/mem (Tier 1) |
| B4, B5 | Q171 | Tiers 1 and 2 only; binding-backed items; E214 at use; std/rw; `FmtSink`/`IoSink` dropped |
| B6 | Q172 | capabilities; fdlibm default; `c_setjmp`; `ct_eq`; freestanding `mem*`; trap hooks; FP flags |
| B7, B8 | Q173 | `IoErr` struct; `pragma(non_exhaustive)`; `timeout_ms` conventions |
| B9, B13 | Q174 | `str` paths; WTF-8; environment snapshot; `poll_interval_ms` |
| B10, B11 | Q175 | insertion order (resolves Q17); streaming `Hash`; `HashMap` and `Map` alias; cancellation points |
| B12 | Q176 | spec/bindings.md |
| B14 | Q177 | `IntoDyn`/`FromDyn` in std/dyn; dyn.md §2.3 fix |
| B15 | Q178 | generated derive proofs; concrete law citation; conjunction lemmas |
| B16 | Q179 | prelude integer methods; `Integer`; std/num; folded `min_value`/`max_value` |
| B17 | Q180 | `Weak` in v1; `clone_by` |
| B18 | library only | ASCII-explicit names; utf8 items |
| B19 | Q158 | test runner (already settled) |
