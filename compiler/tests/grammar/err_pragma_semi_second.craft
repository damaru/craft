// expect: E205 line 8
// Two file pragmas in a row are legal (Q203); a file pragma must still be
// the first item, so the one written after const A is E205 (spec/language.md
// 3.1, Q111).
pragma(dynamic);
pragma(fp(contract));
const A: u32 = 1;
pragma(fp(contract));
