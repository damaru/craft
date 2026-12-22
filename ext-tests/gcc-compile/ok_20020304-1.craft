// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020304-1.c
// tags: portable c89
// c-note: the repeated tagged-pointer idioms are factored into helpers:
// c-note: tag_obj (int-to-pointer tag values, in unsafe), is_tag3,
// c-note: pair_car/pair_cdr (subtract 3, cast, read the union pair_t
// c-note: member, in unsafe) and store_obj0 (indexed store through
// c-note: &vector_t.obj0, in unsafe, as a ptr ptr scmobj). The comma
// c-note: tag expressions after each store are dropped (discarded in
// c-note: C). The two goto labels become returns of builder helpers:
// c-note: label 943 is build_943 (list-length offsets 37/42), label 948
// c-note: is build_948 (inner vector, tags 55/56); the fall-through
// c-note: leaf blocks are build_simple with their constant tags
// c-note: (50/54, 49/53, 48/52, 47/51). Parameters are renamed
// c-note: (where -> where_v). Tag constants ((n << 2) | 2) are folded
// c-note: by tag_obj.
struct pair_s {
    car: ptr scmobj,
    cdr: ptr scmobj
}
struct vector_s {
    header: c_long,
    length: i32,
    obj0: ptr scmobj
}
union scmobj {
    pair_t: pair_s,
    vector_t: vector_s
}
type obj_t = ptr scmobj;
extern "C" {
    fn create_vector(n: i32) -> obj_t;
    fn make_pair(a: obj_t, b: obj_t) -> obj_t;
    fn bgl_list_length(x: obj_t) -> c_long;
    fn BGl_equalzf3zf3zz__r4_equivalence_6_2z00(a: obj_t, b: obj_t) -> i32;
}
fn tag_obj(v: c_long) -> obj_t {
    var r: obj_t = null;
    unsafe {
        r = v as ptr scmobj;
    }
    return r;
}
fn is_tag3(x: obj_t) -> bool {
    var r: bool = false;
    unsafe {
        r = ((x as c_long) & (3 as c_long)) == (3 as c_long);
    }
    return r;
}
fn pair_car(x: obj_t) -> obj_t {
    var r: obj_t = null;
    unsafe {
        var t: obj_t = ((x as c_long) - (3 as c_long)) as ptr scmobj;
        r = (*t).pair_t.car;
    }
    return r;
}
fn pair_cdr(x: obj_t) -> obj_t {
    var r: obj_t = null;
    unsafe {
        var t: obj_t = ((x as c_long) - (3 as c_long)) as ptr scmobj;
        r = (*t).pair_t.cdr;
    }
    return r;
}
fn store_obj0(v: obj_t, idx: i32, val: obj_t) -> void {
    unsafe {
        var vp: ptr ptr scmobj = (&(*v).vector_t.obj0) as ptr ptr scmobj;
        vp[idx as usize] = val;
    }
}
fn build_943(formals: obj_t, body: obj_t, where_v: obj_t, named: obj_t, loc: obj_t, len_if: i32, len_else: i32) -> obj_t {
    var tag6: obj_t = tag_obj(6);
    if (named != tag6) {
        var v: obj_t = create_vector(3);
        var arg: obj_t = make_pair(where_v, body);
        store_obj0(v, 2, arg);
        store_obj0(v, 1, loc);
        var ln: c_long = bgl_list_length(formals);
        var tv: obj_t = tag_obj(((ln + (len_if as c_long)) << (2 as c_long)) | (1 as c_long));
        store_obj0(v, 0, tv);
        return v;
    } else {
        var v: obj_t = create_vector(3);
        store_obj0(v, 2, body);
        store_obj0(v, 1, loc);
        var ln: c_long = bgl_list_length(formals);
        var tv: obj_t = tag_obj(((ln + (len_else as c_long)) << (2 as c_long)) | (1 as c_long));
        store_obj0(v, 0, tv);
        return v;
    }
}
fn build_simple(body: obj_t, where_v: obj_t, named: obj_t, loc: obj_t, c_if: i32, c_else: i32) -> obj_t {
    var tag6: obj_t = tag_obj(6);
    if (named != tag6) {
        var v: obj_t = create_vector(3);
        var arg: obj_t = make_pair(where_v, body);
        store_obj0(v, 2, arg);
        store_obj0(v, 1, loc);
        store_obj0(v, 0, tag_obj(((c_if as c_long) << (2 as c_long)) | (1 as c_long)));
        return v;
    } else {
        var v: obj_t = create_vector(3);
        store_obj0(v, 2, body);
        store_obj0(v, 1, loc);
        store_obj0(v, 0, tag_obj(((c_else as c_long) << (2 as c_long)) | (1 as c_long)));
        return v;
    }
}
fn build_948(formals: obj_t, body: obj_t, where_v: obj_t, named: obj_t, loc: obj_t) -> obj_t {
    var tag6: obj_t = tag_obj(6);
    if (named != tag6) {
        var v: obj_t = create_vector(3);
        var inner: obj_t = create_vector(3);
        store_obj0(inner, 2, formals);
        store_obj0(inner, 1, body);
        store_obj0(inner, 0, where_v);
        store_obj0(v, 2, inner);
        store_obj0(v, 1, loc);
        store_obj0(v, 0, tag_obj(((55 as c_long) << (2 as c_long)) | (1 as c_long)));
        return v;
    } else {
        var v: obj_t = create_vector(3);
        var arg: obj_t = make_pair(body, formals);
        store_obj0(v, 2, arg);
        store_obj0(v, 1, loc);
        store_obj0(v, 0, tag_obj(((56 as c_long) << (2 as c_long)) | (1 as c_long)));
        return v;
    }
}
fn BGl_evcompilezd2lambdazd2zz__evcompilez00(formals: obj_t, body: obj_t, where_v: obj_t, named: obj_t, loc: obj_t) -> obj_t {
    var tag2: obj_t = tag_obj(2);
    if (BGl_equalzf3zf3zz__r4_equivalence_6_2z00(formals, tag2) != 0) {
        return build_943(formals, body, where_v, named, loc, 37, 42);
    } else {
        if (is_tag3(formals)) {
            if (BGl_equalzf3zf3zz__r4_equivalence_6_2z00(formals, tag2) != 0) {
                return build_943(formals, body, where_v, named, loc, 37, 42);
            } else {
                var cdr1: obj_t = pair_cdr(formals);
                if (is_tag3(cdr1)) {
                    if (BGl_equalzf3zf3zz__r4_equivalence_6_2z00(cdr1, tag2) != 0) {
                        return build_943(formals, body, where_v, named, loc, 37, 42);
                    } else {
                        var cdr2: obj_t = pair_cdr(cdr1);
                        if (is_tag3(cdr2)) {
                            if (BGl_equalzf3zf3zz__r4_equivalence_6_2z00(cdr2, tag2) != 0) {
                                return build_943(formals, body, where_v, named, loc, 37, 42);
                            } else {
                                var cdr3: obj_t = pair_cdr(cdr2);
                                if (is_tag3(cdr3)) {
                                    if (BGl_equalzf3zf3zz__r4_equivalence_6_2z00(cdr3, tag2) != 0) {
                                        return build_943(formals, body, where_v, named, loc, 37, 42);
                                    } else {
                                        var t4128: bool = is_tag3(pair_car(formals));
                                        if (t4128) {
                                            return build_948(formals, body, where_v, named, loc);
                                        } else {
                                            var t4175: bool = is_tag3(pair_car(pair_cdr(formals)));
                                            if (t4175) {
                                                return build_948(formals, body, where_v, named, loc);
                                            } else {
                                                var t4181: bool = is_tag3(pair_car(pair_cdr(pair_cdr(formals))));
                                                if (t4181) {
                                                    return build_948(formals, body, where_v, named, loc);
                                                } else {
                                                    return build_948(formals, body, where_v, named, loc);
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    var t4189: bool = is_tag3(pair_car(formals));
                                    if (t4189) {
                                        return build_948(formals, body, where_v, named, loc);
                                    } else {
                                        var t4193: bool = is_tag3(pair_car(pair_cdr(formals)));
                                        if (t4193) {
                                            return build_948(formals, body, where_v, named, loc);
                                        } else {
                                            var t4199: bool = is_tag3(pair_car(pair_cdr(pair_cdr(formals))));
                                            if (t4199) {
                                                return build_948(formals, body, where_v, named, loc);
                                            } else {
                                                return build_simple(body, where_v, named, loc, 50, 54);
                                            }
                                        }
                                    }
                                }
                            }
                        } else {
                            var t4238: bool = is_tag3(pair_car(formals));
                            if (t4238) {
                                return build_948(formals, body, where_v, named, loc);
                            } else {
                                var t4242: bool = is_tag3(pair_car(cdr1));
                                if (t4242) {
                                    return build_948(formals, body, where_v, named, loc);
                                } else {
                                    return build_simple(body, where_v, named, loc, 49, 53);
                                }
                            }
                        }
                    }
                } else {
                    var t4277: bool = is_tag3(pair_car(formals));
                    if (t4277) {
                        return build_948(formals, body, where_v, named, loc);
                    } else {
                        return build_simple(body, where_v, named, loc, 48, 52);
                    }
                }
            }
        } else {
            return build_simple(body, where_v, named, loc, 47, 51);
        }
    }
}
