# Neovim support for Craft

Copy this directory into a Neovim package, or add it to `runtimepath`:

```vim
set runtimepath+=/path/to/safec/editors/nvim
```

The plugin provides:
- `*.craft` filetype detection (`ftdetect/craft.vim`)
- syntax highlighting and comment configuration (`syntax/`, `ftplugin/`)
- LSP auto-start for `craft lsp` (`plugin/craft.lua`)
- `:CraftFormat` and `:CraftRestart`

Requirements: Neovim 0.8+ and `craft` on `PATH` (or `vim.g.craft_executable`).
`craft fmt --stdin` is also configured as `formatprg` for `gq`.
