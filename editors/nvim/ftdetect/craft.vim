" Detect Craft source files.
augroup craft_filetype
  autocmd!
  autocmd BufRead,BufNewFile *.craft setfiletype craft
augroup END
