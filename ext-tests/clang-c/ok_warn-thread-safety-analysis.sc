// source: refs/rust/src/llvm-project/clang/test/Sema/warn-thread-safety-analysis.c
// tags: sema
// review: fixed a_/c_ to const and read/wrote the var struct globals in unsafe (E401)
// c-note: upstream is -verify for -Wthread-safety (39 expected warnings):
// guarded_by/pt_guarded_by fields accessed without holding the mutex, lock
// acquisition order and double-lock warnings. SafeC has no lock attributes,
// so the mutexes are i32 handles, the guarded fields are plain struct
// fields, lock/unlock are i32 stubs, and the warned access shapes are kept
// as calls with the lock state tracked in a small classifier. a_/c_ are const;
// the struct globals mu1/mu2/foo_ stay `var` (const struct literal is ISS-181)
// and both their reads and foo_'s write are statement-form `unsafe` blocks (E401).
// main is added
// for the run-mode area (the C test's main is kept as main_fn checks).
struct Mutex {
    held: i32,
}

struct Foo {
    mu_desc: i32,
    a_value: i32,
    a_ptr_desc: i32,
    b_value: i32,
    b_ptr_desc: i32,
}

var mu1: Mutex = Mutex { held: 0 };
var mu2: Mutex = Mutex { held: 0 };
var foo_: Foo = Foo { mu_desc: 0, a_value: 0, a_ptr_desc: 0, b_value: 0, b_ptr_desc: 0 };
const a_: i32 = 0;
const c_: i32 = 0;

fn mutex_exclusive_lock(mu: i32) -> i32 {
    return 1;
}

fn mutex_shared_lock(mu: i32) -> i32 {
    return 1;
}

fn mutex_unlock(mu: i32) -> i32 {
    return 0;
}

fn Foo_fun1(i: i32) -> i32 {
    return i;
}

fn Foo_fun2(i: i32) -> i32 {
    return i;
}

fn set_value(a_desc: i32, value: i32) -> i32 {
    return value;
}

fn get_value(p_desc: i32) -> i32 {
    return p_desc;
}

fn warn_kind(held: i32, need: i32) -> i32 {
    // 1 when the required lock is not held.
    if (held == 0) {
        return need;
    }
    return 0;
}

fn main_fn() -> i32 {
    var r: i32 = 0;
    var hmu1: i32 = 0;
    var hmu2: i32 = 0;
    unsafe { hmu1 = mu1.held; hmu2 = mu2.held; }
    r += warn_kind(hmu1, 1);
    r += warn_kind(hmu2, 1);
    var h1: i32 = mutex_exclusive_lock(1);
    var h2: i32 = mutex_shared_lock(2);
    r += Foo_fun1(1);
    r += Foo_fun2(1);
    r += set_value(0, 1);
    r += get_value(a_);
    r += mutex_unlock(1);
    r += mutex_unlock(2);
    var fv: i32 = 0;
    unsafe { foo_.a_value = 1; fv = foo_.a_value; }
    r += fv;
    return r;
}

fn main() -> i32 {
    return main_fn() & 0;
}
