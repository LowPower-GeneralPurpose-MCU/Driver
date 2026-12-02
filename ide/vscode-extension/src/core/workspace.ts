import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";

function isRepo(dir: string): boolean {
  return fs.existsSync(path.join(dir, "tools", "soc-build.py"));
}

export function walkToRepo(start: string): string | undefined {
  let dir = start;
  while (true) {
    if (isRepo(dir)) {
      return dir;
    }
    const parent = path.dirname(dir);
    if (parent === dir) {
      return undefined;
    }
    dir = parent;
  }
}

export function repoRoot(): string {
  const starts: string[] = [];
  const editor = vscode.window.activeTextEditor?.document.uri;
  if (editor?.scheme === "file") {
    starts.push(path.dirname(editor.fsPath));
  }
  for (const folder of vscode.workspace.workspaceFolders ?? []) {
    starts.push(folder.uri.fsPath);
  }
  for (const start of starts) {
    const found = walkToRepo(start);
    if (found) {
      return found;
    }
  }
  throw new Error("Open a file inside the Driver repository, then run the SoC command again.");
}

export function tool(name: string): string {
  return path.join(repoRoot(), "tools", name);
}
