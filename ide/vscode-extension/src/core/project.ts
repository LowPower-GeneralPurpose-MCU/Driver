import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";
import { walkToRepo } from "./workspace";

interface SocConfig {
  name: string;
  board: string;
  boot: string;
}

export const BOARDS = ["kv260", "asic"];

export const TEMPLATES = ["blink", "uart_hello", "cpp_hello"];

export function readConfig(dir: string): SocConfig {
  const file = path.join(dir, "soc.json");
  if (!fs.existsSync(file)) {
    throw new Error(`No soc.json in ${dir}`);
  }
  return JSON.parse(fs.readFileSync(file, "utf8")) as SocConfig;
}

export function writeConfig(dir: string, config: SocConfig): void {
  fs.writeFileSync(path.join(dir, "soc.json"), JSON.stringify(config, null, 2) + "\n");
}

export function projectFromEditor(): string | undefined {
  const current = vscode.window.activeTextEditor?.document.uri;
  if (current?.scheme !== "file") {
    return undefined;
  }
  const root = walkToRepo(path.dirname(current.fsPath));
  if (!root) {
    return undefined;
  }
  let start = path.dirname(current.fsPath);
  while (start.startsWith(root)) {
    if (fs.existsSync(path.join(start, "soc.json"))) {
      return start;
    }
    const parent = path.dirname(start);
    if (parent === start) {
      break;
    }
    start = parent;
  }
  return undefined;
}

export async function projectDir(): Promise<string | undefined> {
  const found = projectFromEditor();
  if (found) {
    return found;
  }
  const picked = await vscode.window.showOpenDialog({
    canSelectFiles: false,
    canSelectFolders: true,
    openLabel: "Select SoC project",
  });
  return picked?.[0].fsPath;
}
