" Minimal indentation for Craft; braces add one shiftwidth per level.
if exists("b:did_indent")
  finish
endif
let b:did_indent = 1
setlocal indentexpr=GetCraftIndent()
setlocal indentkeys=0{,0},0),0],0,,!^F,o,O
setlocal nolisp
setlocal nosmartindent

function! GetCraftIndent()
  let l:prev = getline(v:lnum - 1)
  let l:line = getline(v:lnum)
  if l:line =~ '^\s*[}\])]'
    return max([indent(v:lnum - 1) - shiftwidth(), 0])
  endif
  let l:cur = l:prev
  let l:cur = substitute(l:cur, '"\([^"\\]\|\\.\)*"', '', 'g')
  let l:cur = substitute(l:cur, '//.*$', '', 'g')
  let l:cur = substitute(l:cur, '/\*.*\*/', '', 'g')
  let l:base = indent(v:lnum - 1)
  let l:opens = len(substitute(l:cur, '[^{]', '', 'g'))
  let l:closes = len(substitute(l:cur, '[^}]', '', 'g'))
  return max([l:base + (l:opens - l:closes) * shiftwidth(), 0])
endfunction
