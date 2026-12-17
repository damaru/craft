// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20051216-1.c
// tags: portable c89 needs-cpp
// c-note: __SIZE_TYPE__ becomes usize. The fn named test is
// c-note: renamed test_fn (test is reserved). The compound
// c-note: assignment (n_points_max[asi] <<= 1) inside the realloc
// c-note: argument is sequenced into explicit statements. Loop
// c-note: counters i and j are declared once and used in manual
// c-note: while loops (a second for(var i) in one block is E201).
struct A {
    x: f64,
    y: f64
}
struct B {
    x0: f64,
    y0: f64,
    x1: f64,
    y1: f64
}
struct C {
    n_points: i32,
    dir: i32,
    bbox: B,
    points: ptr A
}
struct D {
    n_segs: i32,
    segs: [1]C
}
extern "C" {
    fn malloc(n: usize) -> ptr void;
    fn realloc(p: ptr void, n: usize) -> ptr void;
    fn foo(first_share: i32, i: i32, active_segs: ptr i32, n_active_segs: i32, cursor: ptr i32, ips: ptr ptr A, n_ips: ptr i32, n_ips_max: ptr i32, vp: ptr D, seg_map: ptr i32, new_vp: ptr ptr D, n_segs_max: ptr i32, n_points_max: ptr ptr i32) -> void;
    fn baz(a: A, b: A, c: A, d: A) -> i32;
}
fn bar(svp: ptr D, n_points_max: ptr i32, p: A, seg_map: ptr i32, active_segs: ptr i32, i: i32) -> void {
    var asi: i32 = 0;
    var n_points: i32 = 0;
    var seg: ptr C = null;
    unsafe {
        asi = seg_map[active_segs[i as usize] as usize];
        seg = (&(*svp).segs[asi as usize]) as ptr C;
        n_points = (*seg).n_points;
        var newcap: i32 = n_points_max[asi as usize] << 1;
        n_points_max[asi as usize] = newcap;
        var sz: usize = (newcap as usize) * sizeof(A);
        var raw: ptr void = realloc((*seg).points as ptr void, sz);
        (*seg).points = raw as ptr A;
        (*seg).points[n_points as usize] = p;
        (*seg).bbox.y1 = p.y;
        (*seg).n_points += 1;
    }
}
fn test_fn(vp: ptr D) -> ptr D {
    var active_segs: ptr i32 = null;
    var n_active_segs: i32 = 0;
    var cursor: ptr i32 = null;
    var seg_idx: i32 = 0;
    var y: f64 = 0.0;
    var share_x: f64 = 0.0;
    var tmp1: i32 = 0;
    var tmp2: i32 = 0;
    var asi: i32 = 0;
    var i: i32 = 0;
    var j: i32 = 0;
    var n_ips: ptr i32 = null;
    var n_ips_max: ptr i32 = null;
    var n_segs_max: i32 = 16;
    var ips: ptr ptr A = null;
    var p_curs: A = A { x: 0.0, y: 0.0 };
    var pts: ptr A = null;
    var new_vp: ptr D = null;
    var n_points_max: ptr i32 = null;
    var seg_map: ptr i32 = null;
    var first_share: i32 = -1;
    var vp_segs: i32 = 0;
    n_segs_max = 16;
    unsafe {
        var raw0: ptr void = malloc(sizeof(D) + (((n_segs_max - 1) as usize) * sizeof(C)));
        new_vp = raw0 as ptr D;
        (*new_vp).n_segs = 0;
        vp_segs = (*vp).n_segs;
    }
    if (vp_segs == 0) {
        return new_vp;
    }
    unsafe {
        var ra: ptr void = malloc((vp_segs as usize) * sizeof(i32));
        active_segs = ra as ptr i32;
        var rb: ptr void = malloc((vp_segs as usize) * sizeof(i32));
        cursor = rb as ptr i32;
        var rc: ptr void = malloc((vp_segs as usize) * sizeof(i32));
        seg_map = rc as ptr i32;
        var rd: ptr void = malloc((vp_segs as usize) * sizeof(i32));
        n_ips = rd as ptr i32;
        var re: ptr void = malloc((vp_segs as usize) * sizeof(i32));
        n_ips_max = re as ptr i32;
        var rf: ptr void = malloc((vp_segs as usize) * sizeof(ptr A));
        ips = rf as ptr ptr A;
        var rg: ptr void = malloc((n_segs_max as usize) * sizeof(i32));
        n_points_max = rg as ptr i32;
    }
    n_active_segs = 0;
    seg_idx = 0;
    unsafe {
        y = (*vp).segs[0 as usize].points[0 as usize].y;
    }
    while (true) {
        var again: bool = false;
        unsafe {
            again = (seg_idx < (*vp).n_segs) || (n_active_segs > 0);
        }
        if (!again) {
            break;
        }
        i = 0;
        while (i < n_active_segs) {
            var dec_i: bool = false;
            unsafe {
                asi = active_segs[i as usize];
                var cc1: bool = ((*vp).segs[asi as usize].n_points - 1) == cursor[asi as usize];
                var cc2: bool = (*vp).segs[asi as usize].points[cursor[asi as usize] as usize].y == y;
                dec_i = cc1 && cc2;
            }
            if (dec_i) {
                i -= 1;
            }
            i += 1;
        }
        while (true) {
            var enter: bool = false;
            unsafe {
                enter = (seg_idx < (*vp).n_segs) && (y == (*vp).segs[seg_idx as usize].points[0 as usize].y);
            }
            if (!enter) {
                break;
            }
            unsafe {
                cursor[seg_idx as usize] = 0;
                n_ips[seg_idx as usize] = 1;
                n_ips_max[seg_idx as usize] = 2;
                var rh: ptr void = malloc((n_ips_max[seg_idx as usize] as usize) * sizeof(A));
                ips[seg_idx as usize] = rh as ptr A;
                ips[seg_idx as usize][0 as usize] = (*vp).segs[seg_idx as usize].points[0 as usize];
                var ri: ptr void = malloc((16 as usize) * sizeof(A));
                pts = ri as ptr A;
                pts[0 as usize] = (*vp).segs[seg_idx as usize].points[0 as usize];
            }
            tmp1 = seg_idx;
            j = i;
            while (j < n_active_segs) {
                unsafe {
                    tmp2 = active_segs[j as usize];
                    active_segs[j as usize] = tmp1;
                    tmp1 = tmp2;
                }
                j += 1;
            }
            unsafe {
                active_segs[n_active_segs as usize] = tmp1;
            }
            n_active_segs += 1;
            seg_idx += 1;
        }
        first_share = -1;
        share_x = 0.0;
        i = 0;
        while (i < n_active_segs) {
            unsafe {
                asi = active_segs[i as usize];
                p_curs = ips[asi as usize][1 as usize];
            }
            if (p_curs.y == y) {
                bar(new_vp, n_points_max, p_curs, seg_map, active_segs, i);
                var nv: i32 = 0;
                unsafe {
                    n_ips[asi as usize] -= 1;
                    nv = n_ips[asi as usize];
                }
                j = 0;
                while (j < nv) {
                    unsafe {
                        ips[asi as usize][j as usize] = ips[asi as usize][(j + 1) as usize];
                    }
                    j += 1;
                }
                if ((first_share < 0) || (p_curs.x != share_x)) {
                    foo(first_share, i, active_segs, n_active_segs, cursor, ips, n_ips, n_ips_max, vp, seg_map, (&new_vp) as ptr ptr D, (&n_segs_max) as ptr i32, (&n_points_max) as ptr ptr i32);
                    first_share = i;
                    share_x = p_curs.x;
                }
            } else {
                foo(first_share, i, active_segs, n_active_segs, cursor, ips, n_ips, n_ips_max, vp, seg_map, (&new_vp) as ptr ptr D, (&n_segs_max) as ptr i32, (&n_points_max) as ptr ptr i32);
                first_share = -1;
            }
            i += 1;
        }
    }
    return new_vp;
}
