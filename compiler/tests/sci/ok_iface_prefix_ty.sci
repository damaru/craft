(sci 3)
(@unit
  (unit "ok_iface_prefix_ty.sc" (src "e6ebd7c604c1ea7d5599eefe5ba643d0931ab7063edbe1612f21d1a626bcdd59") (provided no) (dynamic no))
)
(@config
  (config (hash "21317997b78723dee9c56202dc95f6a2b26e70d459c8e3ae662fd6b8017ecf7a") (kv "cc" "family=unknown\nmacro=\nversion=unknown\n") (kv "fp-flags" "fp=strict\n") (kv "test" "no") (target "host") (test no) (dynamic no))
)
(@imports)
(@decls
  (struct pub P (pragmas) (generics) (field pub p (ty (ctor ptr (const (prim c_char))))) (field pub shared (ty (ctor ref (prim i32)))) (field pub exclusive (ty (ctor mut (prim i32)))) (field pub owned (ty (ctor own (prim u8)))))
  (fn pub first (generics) (params (param x (ctor ptr (const (prim c_char))))) (ret (ctor ptr (const (prim c_char)))) (flags))
)
(@cexports
  (cexport P struct "sc_U18ok_iface_prefix_tyU2scT1P" pub)
  (cexport first fn "sc_U18ok_iface_prefix_tyU2scF5first" pub)
)
(@laws
  (prelude-sha256 "00372d74fba766fc99b2311e3df059bac0cd15aba9370421eebdd96827b47047")
)
