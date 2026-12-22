// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially two-count refcount overflow,
// Acquire/Release fencing on Arc.drop, and Drop of payload vs control block),
// and runtime-tested once M6/M8/M9 land.
//
// Spec:         spec/lib/rc.md, spec/memory.md §2
// Bindings:     std/atomic (thread binding for Arc/ArcWeak)
// Revisit for:  M6/M9 runtime & TSan tests; M7 note on E513 interior mutability.
//
// REVISIT-M7-RULES:
//   - Two-count invariant: strong >= 1 => weak >= 1 (implicit weak ref held by
//     all strong refs combined); payload dropped on strong == 0; control block
//     freed on weak == 0; overflow trap on strong == usize.max.
//   - Per spec/rules.md §C.5 (E513): Rc/Arc are excluded from `by proof`.
// ============================================================================

use atomic = include(std/atomic.sc);

extern "C" {
    fn sc_rt_alloc(n: usize, elem_size: usize) -> ptr void;
    fn sc_rt_free(p: ptr void) -> void;
}

struct RcBox(T: type) {
    strong: usize,
    weak: usize,
    value: T,
}

struct ArcBox(T: type) {
    strong: atomic.Atomic(usize),
    weak: atomic.Atomic(usize),
    value: T,
}

pub struct Rc(T: type) {
    box_ptr: ptr RcBox(T),
}

pub struct Weak(T: type) {
    box_ptr: ptr RcBox(T),
}

pub struct Arc(T: type) {
    box_ptr: ptr ArcBox(T),
}

pub struct ArcWeak(T: type) {
    box_ptr: ptr ArcBox(T),
}

// ---- Rc(T) ----

pub fn Rc(T: type).try_new(v: T) -> Result(Rc(T), T) {
    unsafe {
        const raw: ptr void = sc_rt_alloc(1, sizeof(RcBox(T)));
        if raw == null { return Err(v); }
        const bp: ptr RcBox(T) = raw as ptr RcBox(T);
        (*bp).strong = 1;
        (*bp).weak = 1;
        (*bp).value = v;
        return Ok(Rc { box_ptr: bp });
    }
}

pub fn Rc(T: type).new(v: T) -> Rc(T) {
    match Rc.try_new(v) {
        Ok(r) => { return r; }
        Err(_) => { trap("Rc.new: out of memory"); }
    }
}

pub fn Rc(T: type).get(a: lifetime, self: ref(a, Rc(T))) -> ref(a, T) {
    unsafe { return &(*self.box_ptr).value; }
}

pub fn Rc(T: type).strong_count(self: &Rc(T)) -> usize {
    unsafe { return (*self.box_ptr).strong; }
}

pub fn Rc(T: type).ptr_eq(self: &Rc(T), other: &Rc(T)) -> bool {
    return self.box_ptr == other.box_ptr;
}

pub fn Rc(T: type).clone(self: &Rc(T)) -> Rc(T) {
    unsafe {
        const bp: ptr RcBox(T) = self.box_ptr;
        if (*bp).strong == usize.max_value() {
            trap("Rc.clone: strong count overflow");
        }
        (*bp).strong = (*bp).strong + 1;
        return Rc { box_ptr: bp };
    }
}

pub fn Rc(T: type).downgrade(self: &Rc(T)) -> Weak(T) {
    unsafe {
        const bp: ptr RcBox(T) = self.box_ptr;
        if (*bp).weak == usize.max_value() {
            trap("Rc.downgrade: weak count overflow");
        }
        (*bp).weak = (*bp).weak + 1;
        return Weak { box_ptr: bp };
    }
}

pub fn Rc(T: type).try_unwrap(var self: Rc(T)) -> Result(T, Rc(T)) {
    unsafe {
        const bp: ptr RcBox(T) = self.box_ptr;
        if bp == null { return Err(self); }
        if (*bp).strong != 1 { return Err(self); }
        const vp: ptr T = (&(*bp).value as ptr const T) as ptr T;
        const v: T = volatile_read(vp);
        (*bp).strong = 0;
        (*bp).weak = (*bp).weak - 1;
        if (*bp).weak == 0 {
            sc_rt_free(bp as ptr void);
        }
        self.box_ptr = null;
        return Ok(v);
    }
}

pub fn rc_drop(T: type, self: ^Rc(T)) -> void {
    unsafe {
        if self.box_ptr == null { return; }
        (*self.box_ptr).strong = (*self.box_ptr).strong - 1;
        if (*self.box_ptr).strong == 0 {
            const vp: ptr T = (&(*self.box_ptr).value as ptr const T) as ptr T;
            drop(*vp);
            (*self.box_ptr).weak = (*self.box_ptr).weak - 1;
            if (*self.box_ptr).weak == 0 {
                sc_rt_free(self.box_ptr as ptr void);
            }
        }
        self.box_ptr = null;
    }
}

satisfy(T: type) Drop(Rc(T)) {
    const drop = rc_drop;
}

// ---- Weak(T) ----

pub fn Weak(T: type).empty() -> Weak(T) {
    return Weak { box_ptr: null };
}

pub fn Weak(T: type).strong_count(self: &Weak(T)) -> usize {
    if self.box_ptr == null { return 0; }
    unsafe { return (*self.box_ptr).strong; }
}

pub fn Weak(T: type).clone(self: &Weak(T)) -> Weak(T) {
    if self.box_ptr == null { return Weak.empty(); }
    unsafe {
        const bp: ptr RcBox(T) = self.box_ptr;
        if (*bp).weak == usize.max_value() {
            trap("Weak.clone: weak count overflow");
        }
        (*bp).weak = (*bp).weak + 1;
        return Weak { box_ptr: bp };
    }
}

pub fn Weak(T: type).upgrade(self: &Weak(T)) -> Option(Rc(T)) {
    if self.box_ptr == null { return None; }
    unsafe {
        const bp: ptr RcBox(T) = self.box_ptr;
        if (*bp).strong == 0 { return None; }
        if (*bp).strong == usize.max_value() {
            trap("Weak.upgrade: strong count overflow");
        }
        (*bp).strong = (*bp).strong + 1;
        return Some(Rc { box_ptr: bp });
    }
}

pub fn weak_drop(T: type, self: ^Weak(T)) -> void {
    unsafe {
        if self.box_ptr == null { return; }
        (*self.box_ptr).weak = (*self.box_ptr).weak - 1;
        if (*self.box_ptr).weak == 0 {
            sc_rt_free(self.box_ptr as ptr void);
        }
        self.box_ptr = null;
    }
}

satisfy(T: type) Drop(Weak(T)) {
    const drop = weak_drop;
}

// ---- Arc(T) ----

pub fn Arc(T: type).try_new(v: T) -> Result(Arc(T), T) {
    unsafe {
        const raw: ptr void = sc_rt_alloc(1, sizeof(ArcBox(T)));
        if raw == null { return Err(v); }
        const bp: ptr ArcBox(T) = raw as ptr ArcBox(T);
        (*bp).strong = atomic.Atomic.new(1 as usize);
        (*bp).weak = atomic.Atomic.new(1 as usize);
        (*bp).value = v;
        return Ok(Arc { box_ptr: bp });
    }
}

pub fn Arc(T: type).new(v: T) -> Arc(T) {
    match Arc.try_new(v) {
        Ok(r) => { return r; }
        Err(_) => { trap("Arc.new: out of memory"); }
    }
}

pub fn Arc(T: type).get(a: lifetime, self: ref(a, Arc(T))) -> ref(a, T) {
    unsafe { return &(*self.box_ptr).value; }
}

pub fn Arc(T: type).strong_count(self: &Arc(T)) -> usize {
    unsafe { return (*self.box_ptr).strong.load(atomic.Ordering.Acquire); }
}

pub fn Arc(T: type).ptr_eq(self: &Arc(T), other: &Arc(T)) -> bool {
    return self.box_ptr == other.box_ptr;
}

pub fn Arc(T: type).clone(self: &Arc(T)) -> Arc(T) {
    unsafe {
        const prev: usize = (*self.box_ptr).strong.fetch_add(1 as usize, atomic.Ordering.Relaxed);
        if prev >= (usize.max_value() / 2) {
            trap("Arc.clone: strong count overflow");
        }
        return Arc { box_ptr: self.box_ptr };
    }
}

pub fn Arc(T: type).downgrade(self: &Arc(T)) -> ArcWeak(T) {
    unsafe {
        const prev: usize = (*self.box_ptr).weak.fetch_add(1 as usize, atomic.Ordering.Relaxed);
        if prev >= (usize.max_value() / 2) {
            trap("Arc.downgrade: weak count overflow");
        }
        return ArcWeak { box_ptr: self.box_ptr };
    }
}

pub fn Arc(T: type).try_unwrap(var self: Arc(T)) -> Result(T, Arc(T)) {
    unsafe {
        const bp: ptr ArcBox(T) = self.box_ptr;
        if bp == null { return Err(self); }
        match (*bp).strong.cas(1 as usize, 0 as usize, atomic.Ordering.AcqRel, atomic.Ordering.Relaxed) {
            Err(_) => { return Err(self); }
            Ok(_) => {
                const vp: ptr T = (&(*bp).value as ptr const T) as ptr T;
                const v: T = volatile_read(vp);
                const wprev: usize = (*bp).weak.fetch_sub(1 as usize, atomic.Ordering.Release);
                if wprev == 1 {
                    atomic.fence(atomic.Ordering.Acquire);
                    sc_rt_free(bp as ptr void);
                }
                self.box_ptr = null;
                return Ok(v);
            }
        }
    }
}

pub fn arc_drop(T: type, self: ^Arc(T)) -> void {
    unsafe {
        if self.box_ptr == null { return; }
        const prev: usize = (*self.box_ptr).strong.fetch_sub(1 as usize, atomic.Ordering.Release);
        if prev == 1 {
            atomic.fence(atomic.Ordering.Acquire);
            const vp: ptr T = (&(*self.box_ptr).value as ptr const T) as ptr T;
            drop(*vp);
            const wprev: usize = (*self.box_ptr).weak.fetch_sub(1 as usize, atomic.Ordering.Release);
            if wprev == 1 {
                atomic.fence(atomic.Ordering.Acquire);
                sc_rt_free(self.box_ptr as ptr void);
            }
        }
        self.box_ptr = null;
    }
}

satisfy(T: type) Drop(Arc(T)) {
    const drop = arc_drop;
}

// ---- ArcWeak(T) ----

pub fn ArcWeak(T: type).empty() -> ArcWeak(T) {
    return ArcWeak { box_ptr: null };
}

pub fn ArcWeak(T: type).strong_count(self: &ArcWeak(T)) -> usize {
    if self.box_ptr == null { return 0; }
    unsafe { return (*self.box_ptr).strong.load(atomic.Ordering.Acquire); }
}

pub fn ArcWeak(T: type).clone(self: &ArcWeak(T)) -> ArcWeak(T) {
    if self.box_ptr == null { return ArcWeak.empty(); }
    unsafe {
        const prev: usize = (*self.box_ptr).weak.fetch_add(1 as usize, atomic.Ordering.Relaxed);
        if prev >= (usize.max_value() / 2) {
            trap("ArcWeak.clone: weak count overflow");
        }
        return ArcWeak { box_ptr: self.box_ptr };
    }
}

pub fn ArcWeak(T: type).upgrade(self: &ArcWeak(T)) -> Option(Arc(T)) {
    if self.box_ptr == null { return None; }
    unsafe {
        var cur: usize = (*self.box_ptr).strong.load(atomic.Ordering.Relaxed);
        while cur > 0 {
            if cur >= (usize.max_value() / 2) {
                trap("ArcWeak.upgrade: strong count overflow");
            }
            match (*self.box_ptr).strong.cas(cur, cur + 1, atomic.Ordering.Acquire, atomic.Ordering.Relaxed) {
                Ok(_) => { return Some(Arc { box_ptr: self.box_ptr }); }
                Err(actual) => { cur = actual; }
            }
        }
        return None;
    }
}

pub fn arc_weak_drop(T: type, self: ^ArcWeak(T)) -> void {
    unsafe {
        if self.box_ptr == null { return; }
        const wprev: usize = (*self.box_ptr).weak.fetch_sub(1 as usize, atomic.Ordering.Release);
        if wprev == 1 {
            atomic.fence(atomic.Ordering.Acquire);
            sc_rt_free(self.box_ptr as ptr void);
        }
        self.box_ptr = null;
    }
}

satisfy(T: type) Drop(ArcWeak(T)) {
    const drop = arc_weak_drop;
}

unsafe satisfy(T: type) Send(Arc(T)) where Send(T), Sync(T) {}
unsafe satisfy(T: type) Sync(Arc(T)) where Send(T), Sync(T) {}
unsafe satisfy(T: type) Send(ArcWeak(T)) where Send(T), Sync(T) {}
unsafe satisfy(T: type) Sync(ArcWeak(T)) where Send(T), Sync(T) {}
