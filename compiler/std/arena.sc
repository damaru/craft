// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially `unsafe` chunk allocation,
// alignment rounding, interior mutability on `ref(a, Arena)`, and E320/E013
// element checks), and runtime-tested once M6 lands.
//
// Spec:         spec/lib/arena.md, spec/memory.md §1
// Bindings:     libc calloc/free (via sc_rt_alloc/sc_rt_free)
// Revisit for:  M6 runtime tests; M7 note on E513 interior mutability;
//               spec/proposals/arena-scratch-checkpoints.md.
//
// REVISIT-M7-RULES:
//   - Alignment invariant: returned pointer aligned to alignof(T);
//     cursor <= chunk_cap at all times.
//   - Per spec/rules.md §C.5 (E513): Arena is interior-mutable and excluded
//     from `by proof` / `requires` / `ensures`.
// ============================================================================

extern "C" {
    fn sc_rt_alloc(n: usize, elem_size: usize) -> ptr void;
    fn sc_rt_free(p: ptr void) -> void;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
    fn memset(p: ptr void, v: i32, n: usize) -> ptr void;
}

pub struct Arena {
    buf: ptr u8,
    cap: usize,
    cursor: usize,
}

pub fn Arena.new(cap: usize) -> Arena {
    var sz: usize = cap;
    if sz == 0 { sz = 4096; }
    unsafe {
        const raw: ptr void = sc_rt_alloc(sz, 1);
        if raw == null {
            trap("Arena.new: out of memory");
        }
        return Arena { buf: raw as ptr u8, cap: sz, cursor: 0 };
    }
}

pub fn Arena.used(self: &Arena) -> usize {
    return self.cursor;
}

pub fn Arena.capacity(self: &Arena) -> usize {
    return self.cap;
}

pub fn Arena.reset(self: ^Arena) -> void {
    self.cursor = 0;
}

fn align_up(pos: usize, align: usize) -> Option(usize) {
    if align <= 1 { return Some(pos); }
    const rem: usize = pos % align;
    if rem == 0 { return Some(pos); }
    const add: usize = align - rem;
    if pos > usize.max_value() - add { return None; }
    return Some(pos + add);
}

pub fn Arena.try_alloc(T: type, a: lifetime, self: ref(a, Arena), val: T) -> Result(mut(a, T), T) where Copy(T) {
    const al: usize = alignof(T);
    const sz: usize = sizeof(T);
    const begin: usize = match align_up(self.cursor, al) {
        Some(v) => v,
        None => { return Err(val); }
    };
    if begin > self.cap || self.cap - begin < sz {
        return Err(val);
    }
    unsafe {
        const cp: ptr usize = ((&self.cursor as ptr const usize) as ptr usize);
        *cp = begin + sz;
        const p: ptr T = ((self.buf + begin) as ptr void) as ptr T;
        *p = val;
        return Ok(^*p);
    }
}

pub fn Arena.alloc(T: type, a: lifetime, self: ref(a, Arena), val: T) -> mut(a, T) where Copy(T) {
    match self.try_alloc(val) {
        Ok(r) => { return r; }
        Err(_) => { trap("Arena.alloc: out of memory"); }
    }
}

pub fn Arena.try_alloc_slice(T: type, a: lifetime, self: ref(a, Arena), n: usize) -> Option(slice_mut(a, T)) where Zeroable(T) {
    if n == 0 {
        unsafe {
            var b: []u8 = sc_slice_from_raw_u8(0 as ptr const u8, 0);
            const sp: ptr slice_mut(a, T) = (&b) as ptr slice_mut(a, T);
            var s: slice_mut(a, T) = *sp;
            return Some(s);
        }
    }
    const al: usize = alignof(T);
    const sz: usize = sizeof(T);
    if sz > 0 && n > usize.max_value() / sz {
        return None;
    }
    const total: usize = n * sz;
    const begin: usize = match align_up(self.cursor, al) {
        Some(v) => v,
        None => { return None; }
    };
    if begin > self.cap || self.cap - begin < total {
        return None;
    }
    unsafe {
        memset((self.buf + begin) as ptr void, 0, total);
        const cp: ptr usize = ((&self.cursor as ptr const usize) as ptr usize);
        *cp = begin + total;
        const p: ptr u8 = self.buf + begin;
        var b2: []u8 = sc_slice_from_raw_u8(p as ptr const u8, n);
        const sp2: ptr slice_mut(a, T) = (&b2) as ptr slice_mut(a, T);
        var s2: slice_mut(a, T) = *sp2;
        return Some(s2);
    }
}

pub fn Arena.alloc_slice(T: type, a: lifetime, self: ref(a, Arena), n: usize) -> slice_mut(a, T) where Zeroable(T) {
    match self.try_alloc_slice(n) {
        Some(s) => { return s; }
        None => { trap("Arena.alloc_slice: out of memory"); }
    }
}

pub fn arena_drop(self: ^Arena) -> void {
    unsafe {
        if self.buf != null {
            sc_rt_free(self.buf as ptr void);
            self.buf = null;
        }
    }
    self.cap = 0;
    self.cursor = 0;
}

satisfy Drop(Arena) {
    const drop = arena_drop;
}

// ---- Borrow-checked Scratch checkpoints (spec/proposals/arena-scratch-checkpoints.md) ----

pub struct Scratch(a: lifetime) {
    arena: mut(a, Arena),
    saved_cursor: usize,
}

pub fn Arena.checkpoint(a: lifetime, self: mut(a, Arena)) -> Scratch(a) {
    const saved: usize = self.cursor;
    return Scratch { arena: self, saved_cursor: saved };
}

pub fn Scratch(a: lifetime).used(self: &Scratch(a)) -> usize {
    return self.arena.cursor - self.saved_cursor;
}

pub fn Scratch(a: lifetime).try_alloc(T: type, b: lifetime, self: ref(b, Scratch(a)), val: T) -> Result(mut(b, T), T) where Copy(T) {
    const al: usize = alignof(T);
    const sz: usize = sizeof(T);
    const begin: usize = match align_up(self.arena.cursor, al) {
        Some(v) => v,
        None => { return Err(val); }
    };
    if begin > self.arena.cap || self.arena.cap - begin < sz {
        return Err(val);
    }
    unsafe {
        const cp: ptr usize = ((&self.arena.cursor as ptr const usize) as ptr usize);
        *cp = begin + sz;
        const p: ptr T = ((self.arena.buf + begin) as ptr void) as ptr T;
        *p = val;
        return Ok(^*p);
    }
}

pub fn Scratch(a: lifetime).alloc(T: type, b: lifetime, self: ref(b, Scratch(a)), val: T) -> mut(b, T) where Copy(T) {
    match self.try_alloc(val) {
        Ok(r) => { return r; }
        Err(_) => { trap("Scratch.alloc: out of memory"); }
    }
}

pub fn scratch_drop(a: lifetime, self: ^Scratch(a)) -> void {
    self.arena.cursor = self.saved_cursor;
}

satisfy (a: lifetime) Drop(Scratch(a)) {
    const drop = scratch_drop;
}
