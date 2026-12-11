// q: Q128
// A method provided by a `satisfy` item is found on the receiver type and
// called through the dot form.
struct Rect { w: f32, h: f32 }

pub requirement Shape(T: type) {
    fn area(self: ref(T)) -> f32;
}

fn rect_area(self: ref(Rect)) -> f32 {
    return self.w * self.h;
}

satisfy Shape(Rect) { const area = rect_area; }

fn f(r: Rect) -> f32 {
    const x: Rect = r;
    return x.area();
}
