pub struct Stack(T: type) {
    buf: [16]T,
    len: usize,
}

pub fn Stack(T: type).new() -> Stack(T) where Zeroable(T) {
    return Stack(T) { buf: [16]T{}, len: 0 };
}

pub fn Stack(T: type).push(self: ^Stack(T), v: T) -> bool {
    if self.len >= 16 {
        return false;
    }
    self.buf[self.len] = v;
    self.len += 1;
    return true;
}

pub fn Stack(T: type).pop(self: ^Stack(T)) -> Option(T) where Copy(T) {
    if self.len == 0 {
        return None;
    }
    self.len -= 1;
    return Some(self.buf[self.len]);
}

fn main() -> i32 {
    var st = Stack(i32).new();
    st.push(10);
    st.push(32);
    const a = st.pop() or 0;
    const b = st.pop() or 0;
    return a + b;
}