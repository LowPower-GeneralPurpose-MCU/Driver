import * as vscode from "vscode";

export function python(): string {
  return vscode.workspace.getConfiguration("soc").get("python", "python");
}

export function baud(): string {
  return String(vscode.workspace.getConfiguration("soc").get("baud", 115200));
}
