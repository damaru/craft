// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-enums.c
// tags: sema aarch64
// review: ok
// c-note: expected-no-diagnostics upstream. arm_sve.h declares enums
// `svpattern` and `svprfop`; the test defines typedef'd structs of the same
// names and checks they do not overload the enums (C keeps tag and ordinary
// namespaces apart). SafeC has one namespace, so the struct shadows are named
// Pat/Prf while the enum tags keep their C spelling; each enum carries the one
// member the test uses. The C file-scope declarations become locals because an
// item-level aggregate initialiser is not constant in the C emitter. main is
// added for the run-mode area.
enum svpattern { SV_ALL }
enum svprfop { SV_PLDL1KEEP }

struct Pat { f: f32 }
struct Prf { f: f32 }

fn main() -> i32 {
    var a1: svpattern = svpattern.SV_ALL;
    var b1: Pat = Pat { f: 1.0 };
    var a2: svprfop = svprfop.SV_PLDL1KEEP;
    var b2: Prf = Prf { f: 1.0 };
    return (a1 as i32) + (a2 as i32) + (b1.f as i32) + (b2.f as i32) - 2;
}
