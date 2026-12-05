pub requirement Shape(T: type) {
    fn area(self: ref(T)) -> f64;
}

pub struct Rect {
    pub w: f64,
    pub h: f64,
}

fn rect_area(self: ref(Rect)) -> f64 {
    return self.w * self.h;
}

satisfy Shape(Rect) {
    const area = rect_area;
}

fn total_area(a: lifetime, items: slice(a, dyn_ref(a, Shape))) -> f64 {
    var acc: f64 = 0.0;
    for s in items {
        acc += s.area();
    }
    return acc;
}

fn main() -> i32 {
    const r1 = Rect { w: 3.0, h: 4.0 };
    const r2 = Rect { w: 5.0, h: 2.0 };
    const arr: [2]dyn_ref(_, Shape) = [2]dyn_ref(_, Shape){
        &r1 as dyn_ref(_, Shape),
        &r2 as dyn_ref(_, Shape),
    };
    const tot = total_area(arr[..]);
    if tot > 20.0 { return 0; }
    return 1;
}