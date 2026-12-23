'use strict';

const vscode = require('vscode');
const cp = require('child_process');

let client = null;

class CraftLspClient {
  constructor(exe, context) {
    this.exe = exe;
    this.context = context;
    this.proc = null;
    this.buf = Buffer.alloc(0);
    this.nextId = 1;
    this.pending = new Map();
    this.diagnostics = vscode.languages.createDiagnosticCollection('craft');
    this.initialized = false;
    this.version = 0;
  }

  async start() {
    this.proc = cp.spawn(this.exe, ['lsp'], { stdio: ['pipe', 'pipe', 'pipe'] });
    this.proc.stdout.on('data', (chunk) => this.onData(chunk));
    this.proc.stderr.on('data', (chunk) => console.error('[craft lsp]', chunk.toString()));
    const fail = (err) => {
      for (const p of this.pending.values()) p.reject(err);
      this.pending.clear();
    };
    this.proc.on('error', (err) => {
      vscode.window.showWarningMessage('Craft language server failed to start: ' + err.message);
      fail(err);
    });
    this.proc.on('exit', () => {
      this.initialized = false;
      fail(new Error('craft lsp exited'));
    });
    const roots = vscode.workspace.workspaceFolders;
    const rootUri = roots && roots.length ? roots[0].uri.toString() : null;
    await this.request('initialize', {
      processId: process.pid,
      rootUri,
      workspaceFolders: roots ? roots.map((f) => ({ uri: f.uri.toString(), name: f.name })) : null,
      capabilities: {
        workspace: { configuration: true, workspaceFolders: true, symbol: { dynamicRegistration: false } },
        textDocument: {
          synchronization: { didSave: true, willSave: false, dynamicRegistration: false },
          publishDiagnostics: { relatedInformation: true },
          hover: { contentFormat: ['markdown', 'plaintext'] },
          definition: { linkSupport: true },
          documentSymbol: { hierarchicalDocumentSymbolSupport: true },
          completion: { completionItem: { snippetSupport: false } },
          references: { dynamicRegistration: false },
          rename: { prepareSupport: false },
          formatting: { dynamicRegistration: false },
          inlayHint: { dynamicRegistration: false }
        }
      },
      initializationOptions: {}
    });
    this.notify('initialized', {});
    this.initialized = true;
    for (const doc of vscode.workspace.textDocuments) {
      if (doc.languageId === 'craft') this.didOpen(doc);
    }
  }

  send(obj) {
    if (!this.proc || this.proc.killed || !this.proc.stdin.writable) return;
    const body = Buffer.from(JSON.stringify(obj), 'utf8');
    this.proc.stdin.write('Content-Length: ' + body.length + '\r\n\r\n');
    this.proc.stdin.write(body);
  }

  request(method, params) {
    if (!this.proc) return Promise.reject(new Error('craft lsp is not running'));
    const id = this.nextId++;
    return new Promise((resolve, reject) => {
      this.pending.set(id, { resolve, reject });
      this.send({ jsonrpc: '2.0', id, method, params });
    });
  }

  notify(method, params) {
    this.send({ jsonrpc: '2.0', method, params });
  }

  onData(chunk) {
    this.buf = Buffer.concat([this.buf, chunk]);
    for (;;) {
      const sep = this.buf.indexOf('\r\n\r\n');
      if (sep < 0) return;
      const header = this.buf.slice(0, sep).toString('ascii');
      const m = /content-length:\s*(\d+)/i.exec(header);
      if (!m) { this.buf = this.buf.slice(sep + 4); continue; }
      const len = parseInt(m[1], 10);
      if (this.buf.length < sep + 4 + len) return;
      const body = this.buf.slice(sep + 4, sep + 4 + len).toString('utf8');
      this.buf = this.buf.slice(sep + 4 + len);
      let msg;
      try { msg = JSON.parse(body); } catch (_) { continue; }
      this.onMessage(msg);
    }
  }

  onMessage(msg) {
    if (msg.id !== undefined && (msg.result !== undefined || msg.error !== undefined)) {
      const p = this.pending.get(msg.id);
      if (p) {
        this.pending.delete(msg.id);
        if (msg.error) p.reject(new Error(msg.error.message || 'craft lsp error'));
        else p.resolve(msg.result);
      }
      return;
    }
    if (msg.method === 'textDocument/publishDiagnostics') this.publishDiagnostics(msg.params);
  }

  publishDiagnostics(params) {
    const uri = vscode.Uri.parse(params.uri);
    const list = (params.diagnostics || []).map((d) => {
      const diag = new vscode.Diagnostic(
        new vscode.Range(d.range.start.line, d.range.start.character, d.range.end.line, d.range.end.character),
        d.message,
        d.severity === 1 ? vscode.DiagnosticSeverity.Error :
        d.severity === 2 ? vscode.DiagnosticSeverity.Warning :
        d.severity === 3 ? vscode.DiagnosticSeverity.Information : vscode.DiagnosticSeverity.Hint
      );
      diag.source = d.source || 'craft';
      if (d.code !== undefined) diag.code = d.code;
      return diag;
    });
    this.diagnostics.set(uri, list);
  }

  didOpen(doc) {
    if (!this.initialized) return;
    this.notify('textDocument/didOpen', {
      textDocument: { uri: doc.uri.toString(), languageId: 'craft', version: doc.version, text: doc.getText() }
    });
  }
  didChange(doc) {
    if (!this.initialized) return;
    this.notify('textDocument/didChange', {
      textDocument: { uri: doc.uri.toString(), version: doc.version },
      contentChanges: [{ text: doc.getText() }]
    });
  }
  didSave(doc) {
    if (!this.initialized) return;
    this.notify('textDocument/didSave', { textDocument: { uri: doc.uri.toString() } });
  }
  didClose(doc) {
    if (!this.initialized) return;
    this.notify('textDocument/didClose', { textDocument: { uri: doc.uri.toString() } });
  }
  async stop() {
    try { if (this.initialized) await this.request('shutdown', null); } catch (_) {}
    try { if (this.proc) { this.notify('exit', null); this.proc.kill(); } } catch (_) {}
    this.diagnostics.dispose();
  }
}

function toRange(r) {
  return new vscode.Range(r.start.line, r.start.character, r.end.line, r.end.character);
}
function toLocation(loc) {
  return new vscode.Location(vscode.Uri.parse(loc.uri), toRange(loc.range));
}
function toSymbol(s) {
  const range = s.range ? toRange(s.range) : new vscode.Range(0, 0, 0, 0);
  const sel = s.selectionRange ? toRange(s.selectionRange) : range;
  const kind = typeof s.kind === 'number' ? s.kind : vscode.SymbolKind.Variable;
  const sym = new vscode.DocumentSymbol(s.name || '', s.detail || '', kind, range, sel);
  if (Array.isArray(s.children)) sym.children = s.children.map(toSymbol);
  return sym;
}

function registerProviders(ctx, lsp) {
  const sel = { scheme: 'file', language: 'craft' };
  ctx.subscriptions.push(
    vscode.languages.registerDefinitionProvider(sel, {
      async provideDefinition(doc, pos) {
        const r = await lsp.request('textDocument/definition', {
          textDocument: { uri: doc.uri.toString() },
          position: { line: pos.line, character: pos.character }
        });
        if (!r) return null;
        return Array.isArray(r) ? r.map(toLocation) : toLocation(r);
      }
    }),
    vscode.languages.registerHoverProvider(sel, {
      async provideHover(doc, pos) {
        const r = await lsp.request('textDocument/hover', {
          textDocument: { uri: doc.uri.toString() },
          position: { line: pos.line, character: pos.character }
        });
        if (!r || !r.contents) return null;
        const c = r.contents;
        const text = typeof c === 'string' ? c : (c.value || '');
        const md = new vscode.MarkdownString(text || '');
        return new vscode.Hover(md, r.range ? toRange(r.range) : undefined);
      }
    }),
    vscode.languages.registerDocumentSymbolProvider(sel, {
      async provideDocumentSymbols(doc) {
        const r = await lsp.request('textDocument/documentSymbol', { textDocument: { uri: doc.uri.toString() } });
        return Array.isArray(r) ? r.map(toSymbol) : [];
      }
    }),
    vscode.languages.registerCompletionItemProvider(sel, {
      async provideCompletionItems(doc, pos) {
        const r = await lsp.request('textDocument/completion', {
          textDocument: { uri: doc.uri.toString() },
          position: { line: pos.line, character: pos.character }
        });
        const items = Array.isArray(r) ? r : (r && Array.isArray(r.items) ? r.items : []);
        return items.map((it) => new vscode.CompletionItem(it.label, it.kind || vscode.CompletionItemKind.Text));
      }
    }, '.', ':'),
    vscode.languages.registerReferenceProvider(sel, {
      async provideReferences(doc, pos) {
        const r = await lsp.request('textDocument/references', {
          textDocument: { uri: doc.uri.toString() },
          position: { line: pos.line, character: pos.character },
          context: { includeDeclaration: true }
        });
        return Array.isArray(r) ? r.map(toLocation) : [];
      }
    }),
    vscode.languages.registerRenameProvider(sel, {
      async provideRenameEdits(doc, pos, newName) {
        const r = await lsp.request('textDocument/rename', {
          textDocument: { uri: doc.uri.toString() },
          position: { line: pos.line, character: pos.character },
          newName
        });
        const edit = new vscode.WorkspaceEdit();
        if (r && r.changes) {
          for (const [uri, edits] of Object.entries(r.changes)) {
            const u = vscode.Uri.parse(uri);
            for (const e of edits) edit.replace(u, toRange(e.range), e.newText);
          }
        }
        return edit;
      }
    }),
    vscode.languages.registerDocumentFormattingEditProvider(sel, {
      async provideDocumentFormattingEdits(doc) {
        const r = await lsp.request('textDocument/formatting', {
          textDocument: { uri: doc.uri.toString() },
          options: { tabSize: 4, insertSpaces: true }
        });
        return Array.isArray(r) ? r.map((e) => vscode.TextEdit.replace(toRange(e.range), e.newText)) : [];
      }
    })
  );
}

async function activate(context) {
  const cfg = vscode.workspace.getConfiguration('craft');
  const exe = cfg.get('executablePath', 'craft');
  client = new CraftLspClient(exe, context);
  try {
    await client.start();
  } catch (e) {
    vscode.window.showWarningMessage('Craft language server unavailable: ' + e.message);
  }
  registerProviders(context, client);
  context.subscriptions.push(
    vscode.workspace.onDidOpenTextDocument((doc) => { if (doc.languageId === 'craft') client.didOpen(doc); }),
    vscode.workspace.onDidChangeTextDocument((e) => { if (e.document.languageId === 'craft') client.didChange(e.document); }),
    vscode.workspace.onDidSaveTextDocument((doc) => { if (doc.languageId === 'craft') client.didSave(doc); }),
    vscode.workspace.onDidCloseTextDocument((doc) => {
      if (doc.languageId === 'craft') {
        client.didClose(doc);
        client.diagnostics.delete(doc.uri);
      }
    }),
    vscode.commands.registerCommand('craft.restartServer', async () => {
      if (client) await client.stop();
      client = new CraftLspClient(exe, context);
      await client.start();
    })
  );
}

async function deactivate() {
  if (client) await client.stop();
  client = null;
}

module.exports = { activate, deactivate };
