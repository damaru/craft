// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113089.c
// tags: portable c89
// c-note: uint16 is a c_ushort alias. All multi-level pointer indexing
// c-note: is inside unsafe; the *predU2-- post-decrement is sequenced.
type uint16 = c_ushort;
fn intrapred_chroma_plane(mb_preds: ptr ptr ptr uint16, max_imgpel_values: ptr i32, crx: i32, cry: i32, px: i32) -> void {
    unsafe {
        for (var uv: i32 = 0; uv < 2; uv += 1) {
            var mb_pred: ptr ptr uint16 = mb_preds[(uv + 1) as usize];
            var predU2: ptr ptr uint16 = (&mb_pred[(px - 2) as usize]) as ptr ptr uint16;
            var upPred: ptr uint16 = (&(mb_pred[(px as usize)][(px as usize)])) as ptr uint16;
            var max_imgpel_value: i32 = max_imgpel_values[(uv as usize)];
            var ih: i32 = upPred[((crx - 1) as usize)] as i32;
            for (var i: i32 = 0; i < crx * 3; i += 1) {
                ih += upPred[((crx * 3) as usize)] as i32;
            }
            var iv: i32 = mb_pred[((cry - 1) as usize)][((px + 1) as usize)] as i32;
            for (var ii: i32 = 0; ii < cry - 1; ii += 1) {
                var pv: uint16 = *(*predU2);
                predU2 = predU2 - 1;
                var w0: uint16 = *(mb_preds[(uv as usize)][(0 as usize)]);
                iv += (ii + 1) * ((w0 as i32) - (pv as i32));
            }
            for (var j: i32 = 0; j < cry; j += 1) {
                for (var i2: i32 = 0; i2 < crx; i2 += 1) {
                    mb_pred[(j as usize)][(i2 as usize)] = ((max_imgpel_value * ((i2 * ih + iv))) as uint16);
                }
            }
        }
    }
}
