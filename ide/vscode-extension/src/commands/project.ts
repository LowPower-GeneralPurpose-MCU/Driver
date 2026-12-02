import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";
import { repoRoot } from "../core/workspace";
import { scaffoldProject, writeEditorFiles } from "../services/projectFiles";
import { BOARDS, TEMPLATES, readConfig, writeConfig, projectDir } from "../core/project";

export async function createProject(): Promise<void> {
  const name = await vscode.window.showInputBox({
    prompt: "Project name",
    value: "blink",
    validateInput: (value) => /^[A-Za-z_][A-Za-z0-9_]*$/.test(value) ? undefined : "Use a C identifier",
  });
  if (!name) {
    return;
  }
  const board = await vscode.window.showQuickPick(BOARDS, { placeHolder: "Target board" });
  if (!board) {
    return;
  }
  const template = await vscode.window.showQuickPick(TEMPLATES, { placeHolder: "Template" });
  if (!template) {
    return;
  }
  const boot = await vscode.window.showQuickPick(
    [
      { label: "sd", description: "SRAM application packaged as firmware.img" },
      { label: "rom", description: "Link into the mask ROM. Needs a new bitstream." },
    ],
    { placeHolder: "Boot mode" }
  );
  if (!boot) {
    return;
  }
  const parent = await vscode.window.showOpenDialog({
    canSelectFolders: true,
    canSelectFiles: false,
    openLabel: "Parent directory",
    defaultUri: vscode.Uri.file(repoRoot()),
  });
  if (!parent) {
    return;
  }
  const dest = path.join(parent[0].fsPath, name);
  if (fs.existsSync(dest)) {
    throw new Error(`Directory already exists: ${dest}`);
  }
  scaffoldProject(dest, template, board);
  writeConfig(dest, { name, board, boot: boot.label });
  const mainFile = fs.existsSync(path.join(dest, "src", "main.cpp"))
    ? path.join(dest, "src", "main.cpp")
    : path.join(dest, "src", "main.c");
  const doc = await vscode.workspace.openTextDocument(mainFile);
  await vscode.window.showTextDocument(doc);
  void vscode.window.showInformationMessage(`Created ${name} for ${board} (${boot.label}). Press Ctrl+Alt+B to build.`);
}

export async function newFile(): Promise<void> {
  const dir = await projectDir();
  if (!dir) {
    return;
  }
  const kind = await vscode.window.showQuickPick(
    [
      { label: "C source", description: "src/*.c", suffix: ".c", folder: "src" },
      { label: "C++ source", description: "src/*.cpp", suffix: ".cpp", folder: "src" },
      { label: "Header", description: "inc/*.h", suffix: ".h", folder: "inc" },
    ],
    { placeHolder: "File kind" }
  );
  if (!kind) {
    return;
  }
  const stem = await vscode.window.showInputBox({
    prompt: "File name without an extension",
    validateInput: (value) => /^[A-Za-z_][A-Za-z0-9_]*$/.test(value) ? undefined : "Use a C identifier",
  });
  if (!stem) {
    return;
  }
  const folder = path.join(dir, kind.folder);
  fs.mkdirSync(folder, { recursive: true });
  const file = path.join(folder, stem + kind.suffix);
  if (fs.existsSync(file)) {
    throw new Error(`File already exists: ${file}`);
  }
  const body = kind.suffix === ".h"
    ? "#pragma once\n"
    : "#include \"soc.h\"\n";
  fs.writeFileSync(file, body);
  const doc = await vscode.workspace.openTextDocument(file);
  await vscode.window.showTextDocument(doc);
}

export async function configureProject(): Promise<void> {
  const dir = await projectDir();
  if (!dir) {
    return;
  }
  const current = readConfig(dir);
  const board = await vscode.window.showQuickPick(BOARDS, {
    placeHolder: `Board (current: ${current.board})`,
  });
  if (!board) {
    return;
  }
  const bootPick = await vscode.window.showQuickPick(
    [
      { label: "sd", description: "Produce firmware.img for the SD loader" },
      { label: "rom", description: "Link into the mask ROM" },
    ],
    { placeHolder: `Boot mode (current: ${current.boot})` }
  );
  if (!bootPick) {
    return;
  }
  writeConfig(dir, { name: current.name, board, boot: bootPick.label });
  writeEditorFiles(dir, board);
  void vscode.window.showInformationMessage(`${current.name} now targets ${board}, boot ${bootPick.label}.`);
}
