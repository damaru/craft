// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-3.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat -Wformat-y2k; the
// c-note: test checks the strftime "-" / "_" / "0" padding flags
// c-note: with width, the "^" / "#" case flags, the mutually
// c-note: exclusive flag pairs, the glibc %P/%k/%l/%s extensions
// c-note: and the %O modifier, including the Y2K warnings.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand (only strftime
// c-note: is used): struct tm is opaque there, so it becomes an
// c-note: empty named struct and const struct tm * becomes
// c-note: ptr const Tm; format literals are passed verbatim
// c-note: (as in ok_c99-strftime-1.sc). The checker does not
// c-note: validate format strings, so warned-about forms
// c-note: type-check as written. main added (compile-only).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%5C%-C%_C%0C", tp);
    var r1: usize = strftime(s, m, "%-5C%_5C%05C%-5d%_5d%05d%-5e%_5e%05e%-5G%_5G%05G", tp);
    var r2: usize = strftime(s, m, "%-5H%_5H%05H%-5I%_5I%05I%-5j%_5j%05j%-5m%_5m%05m", tp);
    var r3: usize = strftime(s, m, "%-5M%_5M%05M%-5S%_5S%05S%-5u%_5u%05u%-5U%_5U%05U", tp);
    var r4: usize = strftime(s, m, "%-5V%_5V%05V%-5w%_5w%05w%-5W%_5W%05W%-5Y%_5Y%05Y", tp);
    var r5: usize = strftime(s, m, "%-5k%_5k%05k%-5l%_5l%05l%-20s%_20s%020s", tp);
    var r6: usize = strftime(s, m, "%-5g%_5g%05g%-5y%_5y%05y", tp);
    var r7: usize = strftime(s, m, "%5a", tp);
    var r8: usize = strftime(s, m, "%-a", tp);
    var r9: usize = strftime(s, m, "%_a", tp);
    var r10: usize = strftime(s, m, "%0a", tp);
    var r11: usize = strftime(s, m, "%5A", tp);
    var r12: usize = strftime(s, m, "%-A", tp);
    var r13: usize = strftime(s, m, "%_A", tp);
    var r14: usize = strftime(s, m, "%0A", tp);
    var r15: usize = strftime(s, m, "%5b", tp);
    var r16: usize = strftime(s, m, "%-b", tp);
    var r17: usize = strftime(s, m, "%_b", tp);
    var r18: usize = strftime(s, m, "%0b", tp);
    var r19: usize = strftime(s, m, "%5B", tp);
    var r20: usize = strftime(s, m, "%-B", tp);
    var r21: usize = strftime(s, m, "%_B", tp);
    var r22: usize = strftime(s, m, "%0B", tp);
    var r23: usize = strftime(s, m, "%5F", tp);
    var r24: usize = strftime(s, m, "%-F", tp);
    var r25: usize = strftime(s, m, "%_F", tp);
    var r26: usize = strftime(s, m, "%0F", tp);
    var r27: usize = strftime(s, m, "%5h", tp);
    var r28: usize = strftime(s, m, "%-h", tp);
    var r29: usize = strftime(s, m, "%_h", tp);
    var r30: usize = strftime(s, m, "%0h", tp);
    var r31: usize = strftime(s, m, "%5n", tp);
    var r32: usize = strftime(s, m, "%-n", tp);
    var r33: usize = strftime(s, m, "%_n", tp);
    var r34: usize = strftime(s, m, "%0n", tp);
    var r35: usize = strftime(s, m, "%5p", tp);
    var r36: usize = strftime(s, m, "%-p", tp);
    var r37: usize = strftime(s, m, "%_p", tp);
    var r38: usize = strftime(s, m, "%0p", tp);
    var r39: usize = strftime(s, m, "%5r", tp);
    var r40: usize = strftime(s, m, "%-r", tp);
    var r41: usize = strftime(s, m, "%_r", tp);
    var r42: usize = strftime(s, m, "%0r", tp);
    var r43: usize = strftime(s, m, "%5R", tp);
    var r44: usize = strftime(s, m, "%-R", tp);
    var r45: usize = strftime(s, m, "%_R", tp);
    var r46: usize = strftime(s, m, "%0R", tp);
    var r47: usize = strftime(s, m, "%5t", tp);
    var r48: usize = strftime(s, m, "%-t", tp);
    var r49: usize = strftime(s, m, "%_t", tp);
    var r50: usize = strftime(s, m, "%0t", tp);
    var r51: usize = strftime(s, m, "%5T", tp);
    var r52: usize = strftime(s, m, "%-T", tp);
    var r53: usize = strftime(s, m, "%_T", tp);
    var r54: usize = strftime(s, m, "%0T", tp);
    var r55: usize = strftime(s, m, "%5X", tp);
    var r56: usize = strftime(s, m, "%-X", tp);
    var r57: usize = strftime(s, m, "%_X", tp);
    var r58: usize = strftime(s, m, "%0X", tp);
    var r59: usize = strftime(s, m, "%5z", tp);
    var r60: usize = strftime(s, m, "%-z", tp);
    var r61: usize = strftime(s, m, "%_z", tp);
    var r62: usize = strftime(s, m, "%0z", tp);
    var r63: usize = strftime(s, m, "%5Z", tp);
    var r64: usize = strftime(s, m, "%-Z", tp);
    var r65: usize = strftime(s, m, "%_Z", tp);
    var r66: usize = strftime(s, m, "%0Z", tp);
    var r67: usize = strftime(s, m, "%5c", tp);
    var r68: usize = strftime(s, m, "%-c", tp);
    var r69: usize = strftime(s, m, "%_c", tp);
    var r70: usize = strftime(s, m, "%0c", tp);
    var r71: usize = strftime(s, m, "%5D", tp);
    var r72: usize = strftime(s, m, "%-D", tp);
    var r73: usize = strftime(s, m, "%_D", tp);
    var r74: usize = strftime(s, m, "%0D", tp);
    var r75: usize = strftime(s, m, "%5x", tp);
    var r76: usize = strftime(s, m, "%-x", tp);
    var r77: usize = strftime(s, m, "%_x", tp);
    var r78: usize = strftime(s, m, "%0x", tp);
    var r79: usize = strftime(s, m, "%5P", tp);
    var r80: usize = strftime(s, m, "%-P", tp);
    var r81: usize = strftime(s, m, "%_P", tp);
    var r82: usize = strftime(s, m, "%0P", tp);
    var r83: usize = strftime(s, m, "%^a%#a%^A%#A%^b%#b%^B%#B%^h%#h%^Z%#Z%#p", tp);
    var r84: usize = strftime(s, m, "%^C", tp);
    var r85: usize = strftime(s, m, "%#C", tp);
    var r86: usize = strftime(s, m, "%^d", tp);
    var r87: usize = strftime(s, m, "%#d", tp);
    var r88: usize = strftime(s, m, "%^e", tp);
    var r89: usize = strftime(s, m, "%#e", tp);
    var r90: usize = strftime(s, m, "%^F", tp);
    var r91: usize = strftime(s, m, "%#F", tp);
    var r92: usize = strftime(s, m, "%^G", tp);
    var r93: usize = strftime(s, m, "%#G", tp);
    var r94: usize = strftime(s, m, "%^H", tp);
    var r95: usize = strftime(s, m, "%#H", tp);
    var r96: usize = strftime(s, m, "%^I", tp);
    var r97: usize = strftime(s, m, "%#I", tp);
    var r98: usize = strftime(s, m, "%^j", tp);
    var r99: usize = strftime(s, m, "%#j", tp);
    var r100: usize = strftime(s, m, "%^m", tp);
    var r101: usize = strftime(s, m, "%#m", tp);
    var r102: usize = strftime(s, m, "%^M", tp);
    var r103: usize = strftime(s, m, "%#M", tp);
    var r104: usize = strftime(s, m, "%^n", tp);
    var r105: usize = strftime(s, m, "%#n", tp);
    var r106: usize = strftime(s, m, "%^p", tp);
    var r107: usize = strftime(s, m, "%^r", tp);
    var r108: usize = strftime(s, m, "%#r", tp);
    var r109: usize = strftime(s, m, "%^R", tp);
    var r110: usize = strftime(s, m, "%#R", tp);
    var r111: usize = strftime(s, m, "%^S", tp);
    var r112: usize = strftime(s, m, "%#S", tp);
    var r113: usize = strftime(s, m, "%^t", tp);
    var r114: usize = strftime(s, m, "%#t", tp);
    var r115: usize = strftime(s, m, "%^T", tp);
    var r116: usize = strftime(s, m, "%#T", tp);
    var r117: usize = strftime(s, m, "%^u", tp);
    var r118: usize = strftime(s, m, "%#u", tp);
    var r119: usize = strftime(s, m, "%^U", tp);
    var r120: usize = strftime(s, m, "%#U", tp);
    var r121: usize = strftime(s, m, "%^V", tp);
    var r122: usize = strftime(s, m, "%#V", tp);
    var r123: usize = strftime(s, m, "%^w", tp);
    var r124: usize = strftime(s, m, "%#w", tp);
    var r125: usize = strftime(s, m, "%^W", tp);
    var r126: usize = strftime(s, m, "%#W", tp);
    var r127: usize = strftime(s, m, "%^X", tp);
    var r128: usize = strftime(s, m, "%#X", tp);
    var r129: usize = strftime(s, m, "%^Y", tp);
    var r130: usize = strftime(s, m, "%#Y", tp);
    var r131: usize = strftime(s, m, "%^z", tp);
    var r132: usize = strftime(s, m, "%#z", tp);
    var r133: usize = strftime(s, m, "%^P", tp);
    var r134: usize = strftime(s, m, "%#P", tp);
    var r135: usize = strftime(s, m, "%^k", tp);
    var r136: usize = strftime(s, m, "%#k", tp);
    var r137: usize = strftime(s, m, "%^l", tp);
    var r138: usize = strftime(s, m, "%#l", tp);
    var r139: usize = strftime(s, m, "%^s", tp);
    var r140: usize = strftime(s, m, "%#s", tp);
    var r141: usize = strftime(s, m, "%^c", tp);
    var r142: usize = strftime(s, m, "%#c", tp);
    var r143: usize = strftime(s, m, "%^D", tp);
    var r144: usize = strftime(s, m, "%#D", tp);
    var r145: usize = strftime(s, m, "%^g", tp);
    var r146: usize = strftime(s, m, "%#g", tp);
    var r147: usize = strftime(s, m, "%^x", tp);
    var r148: usize = strftime(s, m, "%#x", tp);
    var r149: usize = strftime(s, m, "%^y", tp);
    var r150: usize = strftime(s, m, "%#y", tp);
    var r151: usize = strftime(s, m, "%P%k%l%s", tp);
    var r152: usize = strftime(s, m, "%OC%Og%OG%Oj%OY%Oz%Ok%Ol%Os", tp);
    var r153: usize = strftime(s, m, "%OP", tp);
    var r154: usize = strftime(s, m, "%-_5C", tp);
    var r155: usize = strftime(s, m, "%-05C", tp);
    var r156: usize = strftime(s, m, "%_05C", tp);
    var r157: usize = strftime(s, m, "%^#a", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
