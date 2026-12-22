// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071102-1.c
// tags: portable c89
// c-note: struct _NSPoint with its NSPoint typedef is spelled as the
// c-note: named struct NSPoint. static inline is dropped to plain fn.
// c-note: Uninitialised floats are zeroed; the integer 0 argument to
// c-note: NSMakePoint is spelled 0.0.
struct NSPoint {
    x: f32,
    y: f32
}
fn NSMakePoint(x: f32, y: f32) -> NSPoint {
    var point: NSPoint = NSPoint { x: 0.0, y: 0.0 };
    point.x = x;
    point.y = y;
    return point;
}
fn RelativePoint(point: NSPoint, refPoint: NSPoint) -> NSPoint {
    return NSMakePoint(refPoint.x + point.x, refPoint.y + point.y);
}
fn g(refPoint: NSPoint) -> NSPoint {
    var pointA: f32 = 0.0;
    var pointB: f32 = 0.0;
    return RelativePoint(NSMakePoint(0.0, pointA), refPoint);
}
