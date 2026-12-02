import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";
import { repoRoot } from "../core/workspace";
import { python } from "../core/settings";

function contextTemplates(): string {
  return path.join(repoRoot(), "ide", "vscode-extension", "templates");
}

function copyTemplate(fromDir: string, destDir: string): void {
  for (const entry of fs.readdirSync(fromDir, { withFileTypes: true })) {
    const source = path.join(fromDir, entry.name);
    const target = path.join(destDir, entry.name);
    if (entry.isDirectory()) {
      fs.mkdirSync(target, { recursive: true });
      copyTemplate(source, target);
    } else {
      fs.copyFileSync(source, target);
    }
  }
}

export function writeEditorFiles(dest: string, board: string): void {
  const root = repoRoot();
  const buildArgs = [path.join(root, "tools", "soc-build.py"), "--project", dest];
  const cross = vscode.workspace.getConfiguration("soc").get<string>("toolchain", "").trim();
  if (cross) {
    buildArgs.push("--cross", cross);
  }
  const tasks = {
    version: "2.0.0",
    tasks: [
      {
        label: "SoC: Build",
        type: "shell",
        command: python(),
        args: buildArgs,
        group: { kind: "build", isDefault: true },
        problemMatcher: ["$gcc"],
      },
      {
        label: "SoC: Clean",
        type: "shell",
        command: python(),
        args: [...buildArgs, "--clean"],
        problemMatcher: [],
      },
      {
        label: "SoC: Rebuild",
        dependsOrder: "sequence",
        dependsOn: ["SoC: Clean", "SoC: Build"],
        problemMatcher: ["$gcc"],
      },
    ],
  };
  fs.mkdirSync(path.join(dest, ".vscode"), { recursive: true });
  fs.writeFileSync(path.join(dest, ".vscode", "tasks.json"), JSON.stringify(tasks, null, 2) + "\n");
  const props = {
    configurations: [
      {
        name: "RISC-V",
        includePath: [
          path.join(dest, "inc"),
          path.join(root, "sdk", "include"),
          path.join(root, "sdk", "bsp", board),
        ],
        defines: [],
        compilerPath: "riscv-none-elf-gcc",
        cStandard: "c11",
        cppStandard: "c++17",
        intelliSenseMode: "gcc-arm",
      },
    ],
    version: 4,
  };
  fs.writeFileSync(path.join(dest, ".vscode", "c_cpp_properties.json"), JSON.stringify(props, null, 2) + "\n");
}

export function scaffoldProject(dest: string, template: string, board: string): void {
  fs.mkdirSync(path.join(dest, ".vscode"), { recursive: true });
  copyTemplate(path.join(contextTemplates(), template), dest);
  writeEditorFiles(dest, board);
}
