// expect: fail is_sorted
// sort4 is broken: one bubble pass is not enough for four values.
fn sorted(a: [4]i32) -> bool {
    var i: u64 = 0;
    while i < 3 {
        if a[i] > a[i + 1] {
            return false;
        }
        i = i + 1;
    }
    return true;
}

fn sort4(a: [4]i32) -> [4]i32 {
    var r: [4]i32 = a;
    var pass: u64 = 0;
    while pass < 1 {
        var j: u64 = 0;
        while j < 3 {
            if r[j] > r[j + 1] {
                var t: i32 = r[j];
                r[j] = r[j + 1];
                r[j + 1] = t;
            }
            j = j + 1;
        }
        pass = pass + 1;
    }
    return r;
}

law is_sorted over [4]i32 {
    sorted(sort4(x))
}

fn main() -> void {
}
