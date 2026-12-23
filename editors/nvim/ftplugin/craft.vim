" Craft filetype settings.
setlocal commentstring=//\ %s
setlocal comments=://,:///,s1:/*,mb:*,ex:*/
setlocal shiftwidth=4
setlocal softtabstop=4
setlocal tabstop=4
setlocal expandtab
setlocal shiftround
setlocal formatoptions-=t
setlocal formatoptions+=croql
setlocal formatprg=craft\ fmt\ --stdin
if exists('+omnifunc')
  setlocal omnifunc=v:lua.vim.lsp.omnifunc
endif
