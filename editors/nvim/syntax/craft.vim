" Vim syntax file for the Craft programming language.
" Language: Craft (https://github.com/dharmx/craft)
" This is a lightweight keyword/operator syntax; LSP provides semantic
" information through `craft lsp`.

if exists("b:current_syntax")
  finish
endif

syntax case match

syntax keyword craftConditional if else match when while for in select
syntax keyword craftKeyword fn pub const var type struct enum union requirement satisfy
syntax keyword craftKeyword extern unsafe comptime macro where lifetime theorem law
syntax keyword craftKeyword requires ensures proof assume check test diverges old decreases
syntax keyword craftKeyword pragma dynamic exists forall using provide by quote or
syntax keyword craftBoolean true false
syntax keyword craftNull null
syntax keyword craftType i8 i16 i32 i64 isize u8 u16 u32 u64 usize f32 f64 bool char void
syntax keyword craftType c_char c_schar c_uchar c_short c_ushort c_int c_uint c_long c_ulong
syntax keyword craftType c_longlong c_ulonglong c_ssize
syntax keyword craftType Option Result String Vec ref mut own ptr gc dyn_ref dyn_mut dyn_own
syntax keyword craftType Task Cancelled ErrObj Error FmtErr
syntax keyword craftTodo TODO FIXME HACK XXX contained

syntax match craftLineComment "//.*$" contains=craftTodo,@Spell
syntax region craftBlockComment start="/\*" end="\*/" contains=craftTodo,@Spell
syntax region craftString start=+"+ skip=+\\\\\|\\"+ end=+"+ contains=@Spell
syntax match craftRawString /r#*"[^"]*"#*\/\?/
syntax region craftChar start=+'+ skip=+\\\\\|\\'+ end=+'+
syntax match craftNumber "\<0[xX][0-9a-fA-F_]\+\>"
syntax match craftNumber "\<0[bB][01_]\+\>"
syntax match craftNumber "\<0[oO][0-7_]\+\>"
syntax match craftNumber "\<[0-9][0-9_]*\(\.[0-9_]\+\|\([eE][+-]\?[0-9_]\+\)\)\?\>"
syntax match craftDuration "\<[0-9][0-9_]*\(ms\|s\|m\|h\)\>"
syntax match craftOperator "->\|=>\|\.\.=\|\.\.\.\|\.\.\|==\|!=\|<=\|>=\|&&\|||\|<<\|>>\|[+*/%=<>!&|^~?:-]"
syntax match craftFunction "\<[A-Za-z_][A-Za-z0-9_]*\ze\s*("
syntax match craftLifetime "\<[a-z][a-z0-9_]*\ze\s*:" contained
syntax match craftAttribute "@[A-Za-z_][A-Za-z0-9_]*"

highlight default link craftConditional Conditional
highlight default link craftKeyword Keyword
highlight default link craftBoolean Boolean
highlight default link craftNull Constant
highlight default link craftType Type
highlight default link craftTodo Todo
highlight default link craftLineComment Comment
highlight default link craftBlockComment Comment
highlight default link craftString String
highlight default link craftRawString String
highlight default link craftChar Character
highlight default link craftNumber Number
highlight default link craftDuration Number
highlight default link craftOperator Operator
highlight default link craftFunction Function
highlight default link craftLifetime Label
highlight default link craftAttribute PreProc

let b:current_syntax = "craft"
