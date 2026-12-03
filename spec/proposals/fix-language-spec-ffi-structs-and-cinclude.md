# Proposal: Fix FFI Struct Passing and `cinclude` Semantics

Status: **Decided (7a: Choice A, 7b: Choice A)**
Addresses: `spec/language.md` §3.1, §3.3, §13.3; `spec/requirements.md` Design Rule 4, REQ-1.

## Problem

1. **No structs by value in FFI (§13.3):**
   §13.3 states: "A struct, a slice, or an array cannot be passed to a foreign function; a pointer to its first element is passed instead." This violates Design Rule 4 ("Anything possible with C should be allowed") because standard and third-party C APIs pass/return structs by value (`div_t`, `timespec`, `in_addr`, raylib `Vector2`/`Color`, etc.).
2. **Unrealistic `cinclude` (§3.3):**
   §3.3 states: "A C header may be included only where its declarations are valid SafeC. Declarations that are not valid SafeC are an error." Virtually no real C header (`<stdio.h>`, `<unistd.h>`, `<stdlib.h>`) is valid SafeC: they contain `#ifdef`, `#define`, `int`, `unsigned long`, `typedef struct`, and compiler attributes. Advertising `cinclude(stdio.h)` as the replacement for `#include <stdio.h>` (§3.1) is misleading if it rejects real C headers.

## Design Choices

### For FFI Structs by Value
- **Choice A: Allow `struct` values in foreign signatures when all fields are C-ABI-compatible (Recommended)**
  A SafeC `struct` whose fields are primitives, C-ABI aliases, raw pointers, or other C-ABI-compatible structs (no `slice`, `str`, or `enum` with payload) may be passed and returned by value in `unsafe fn` / `extern` declarations.
  - **Pros:** Satisfies Design Rule 4; SafeC structs already lower to identical C99 structs (§4.3a, §14.3).
  - **Cons:** Compiler must emit the matching C struct definition before the foreign prototype.
- **Choice B: Keep the ban and require C wrapper shims**
  - **Pros:** Simpler FFI emitter.
  - **Cons:** Violates Design Rule 4; forces boilerplate C wrappers for common C APIs.

### For `cinclude`
- **Choice A: Restrict `cinclude` to a C99 header translator (like Zig's `translate-c`)**
  Run a C99 preprocessor + declaration parser on the header and map C types/prototypes into SafeC foreign declarations.
  - **Pros:** Makes `cinclude(stdio.h)` actually work on real C headers.
  - **Cons:** Large implementation scope.
- **Choice B: Replace `cinclude` with explicit `extern` / `unsafe fn` declarations and `libsafec` bindings (Recommended)**
  Mark `cinclude` as **TBD** in Annex B and state that foreign C APIs are declared via `extern` blocks / `unsafe fn` (§13.3) or imported from SafeC binding files (`include("c/posix.sc")`).
  - **Pros:** Honest, directly implementable, zero C-preprocessor complexity in the compiler.
  - **Cons:** Users must write or import SafeC `.sc` binding files instead of directly including `.h` files.

## Proposed Resolution

1. In §13.3, allow C-ABI-compatible `struct` types to be passed and returned by value in foreign functions (Choice A).
2. In §3.1 and §3.3, either mark `cinclude` as **TBD** in Annex B in favor of `extern` + `.sc` binding files (Choice B), or explicitly specify that `cinclude` runs a C99 preprocessor/declaration translator (Choice A) rather than requiring C headers to be valid SafeC.