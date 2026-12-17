// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980408-1.c
// tags: portable c89
// c-note: the typedef struct names become the SafeC struct names.
// c-note: Register locals are plain locals, initialised to zero/null.
// c-note: The loop bound image->columns - 1 is hoisted into limit
// c-note: before the loop (the field is read through the pointer in
// c-note: unsafe). Every packet accumulation reads (*s).field and
// c-note: steps s inside unsafe with the C weights kept in order.
// c-note: The q-> field comparisons are sequenced into cond.
struct RunlengthPacket {
    red: c_ushort,
    green: c_ushort,
    blue: c_ushort,
    length: c_ushort,
    index: c_ushort
}
struct Image {
    status: i32,
    temporary: i32,
    filename: [1664]c_char,
    filesize: c_long,
    pipe: i32,
    magick: [1664]c_char,
    comments: ptr c_char,
    label: ptr c_char,
    text: ptr c_char,
    matte: c_uint,
    columns: c_uint,
    rows: c_uint,
    depth: c_uint,
    scene: c_uint,
    number_scenes: c_uint,
    montage: ptr c_char,
    directory: ptr c_char,
    colors: c_uint,
    gamma: f64,
    x_resolution: f32,
    y_resolution: f32,
    mean_error_per_pixel: c_uint,
    normalized_mean_error: f64,
    normalized_maximum_error: f64,
    total_colors: c_ulong,
    signature: ptr c_char,
    packets: c_uint,
    runlength: c_uint,
    packet_size: c_uint,
    packed_pixels: ptr c_uchar,
    magick_time: c_long,
    magick_filename: [1664]c_char,
    magick_columns: c_uint,
    magick_rows: c_uint,
    geometry: ptr c_char,
    page: ptr c_char,
    dispose: c_uint,
    delay: c_uint,
    iterations: c_uint,
    orphan: c_uint,
    previous: ptr Image,
    list: ptr Image,
    next: ptr Image
}
fn MinifyImage(image: ptr Image) -> ptr Image {
    var minified_image: ptr Image = null;
    var q: ptr RunlengthPacket = null;
    var s: ptr RunlengthPacket = null;
    var s0: ptr RunlengthPacket = null;
    var s1: ptr RunlengthPacket = null;
    var s2: ptr RunlengthPacket = null;
    var s3: ptr RunlengthPacket = null;
    var blue: c_ushort = 0;
    var green: c_ushort = 0;
    var red: c_ushort = 0;
    var total_matte: c_ulong = 0;
    var total_blue: c_ulong = 0;
    var total_green: c_ulong = 0;
    var total_red: c_ulong = 0;
    var index: c_ushort = 0;
    var limit: c_uint = 0 as c_uint;
    unsafe {
        limit = (*image).columns - (1 as c_uint);
    }
    for (var x: c_uint = 0 as c_uint; x < limit; x += 2) {
        total_red = 0;
        total_green = 0;
        total_blue = 0;
        total_matte = 0;
        s = s0;
        unsafe {
            total_red = total_red + ((3 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((3 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((3 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((3 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((3 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((3 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((3 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((3 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        s = s1;
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((15 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((15 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((15 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((15 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((15 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((15 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((15 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((15 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        s = s2;
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((15 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((15 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((15 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((15 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((15 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((15 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((15 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((15 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        s = s3;
        unsafe {
            total_red = total_red + ((3 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((3 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((3 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((3 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((7 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((7 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((7 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((7 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        unsafe {
            total_red = total_red + ((3 as c_ulong) * (((*s).red) as c_ulong));
            total_green = total_green + ((3 as c_ulong) * (((*s).green) as c_ulong));
            total_blue = total_blue + ((3 as c_ulong) * (((*s).blue) as c_ulong));
            total_matte = total_matte + ((3 as c_ulong) * (((*s).index) as c_ulong));
            s = s + 1;
        }
        red = ((total_red + 63) >> 7) as c_ushort;
        green = ((total_green + 63) >> 7) as c_ushort;
        blue = ((total_blue + 63) >> 7) as c_ushort;
        index = ((total_matte + 63) >> 7) as c_ushort;
        var cond: bool = false;
        unsafe {
            cond = ((red == (*q).red) && (green == (*q).green) && (blue == (*q).blue) && (index == (*q).index) && (((*q).length as i32) < 65535));
        }
        if (cond) {
            unsafe {
                (*q).length = ((*q).length + (1 as c_ushort)) as c_ushort;
            }
        }
    }
    return minified_image;
}
