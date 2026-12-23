-- Craft editor integration for Neovim.
-- Starts `craft lsp` for Craft buffers. Disable with:
--   vim.g.craft_lsp_enabled = false
-- Override the compiler with:
--   vim.g.craft_executable = "/path/to/craft"
if vim.g.loaded_craft_lsp then
  return
end
vim.g.loaded_craft_lsp = 1

local function craft_root(bufnr)
  local name = vim.api.nvim_buf_get_name(bufnr)
  local dir = vim.fn.fnamemodify(name, ":p:h")
  if vim.fs and vim.fs.root then
    local root = vim.fs.root(dir, { "craft.toml", ".git" })
    if root then return root end
  end
  return dir
end

local function start_craft_lsp(args)
  if vim.g.craft_lsp_enabled == false then return end
  local bufnr = (args and args.buf) or vim.api.nvim_get_current_buf()
  local exe = vim.g.craft_executable or "craft"
  local root = craft_root(bufnr)
  local cmd = { exe, "lsp" }

  if vim.lsp.start then
    vim.lsp.start({
      name = "craft",
      cmd = cmd,
      root_dir = root,
      filetypes = { "craft" },
    }, { bufnr = bufnr })
  elseif vim.lsp.start_client then
    local client_id = vim.lsp.start_client({ name = "craft", cmd = cmd, root_dir = root })
    if client_id then vim.lsp.buf_attach_client(bufnr, client_id) end
  end
end

vim.api.nvim_create_autocmd("FileType", {
  group = vim.api.nvim_create_augroup("craft_lsp", { clear = true }),
  pattern = "craft",
  callback = start_craft_lsp,
})

vim.api.nvim_create_user_command("CraftFormat", function()
  if vim.lsp.buf.format then
    vim.lsp.buf.format({ name = "craft", async = false })
  else
    vim.lsp.buf.formatting_sync(nil, 2000)
  end
end, { desc = "Format the current Craft buffer with craft lsp" })

vim.api.nvim_create_user_command("CraftRestart", function()
  if vim.lsp.get_clients then
    for _, client in ipairs(vim.lsp.get_clients({ name = "craft" })) do
      client.stop()
    end
  elseif vim.lsp.get_active_clients then
    for _, client in ipairs(vim.lsp.get_active_clients({ name = "craft" })) do
      client.stop()
    end
  end
  start_craft_lsp({ buf = vim.api.nvim_get_current_buf() })
end, { desc = "Restart the Craft language server" })
