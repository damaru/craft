// expect: E301 line 6
// q: Q38 Q52
struct Owned { p: ref(i32) }

fn f() -> Owned {
    return Owned { };
}
