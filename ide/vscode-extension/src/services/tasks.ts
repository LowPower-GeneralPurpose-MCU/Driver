import * as vscode from "vscode";
import { repoRoot, tool } from "../core/workspace";
import { python } from "../core/settings";
import { ensureToolchain } from "./toolchain";

export async function runTool(title: string, project: string, args: string[]): Promise<vscode.TaskExecution> {
  if (args[0] === tool("soc-build.py") && !args.includes("--clean")) {
    args = [...args, "--cross", await ensureToolchain()];
  }
  const folder = vscode.workspace.workspaceFolders?.[0];
  const task = new vscode.Task(
    { type: "soc", task: title, project },
    folder ?? vscode.TaskScope.Global,
    title,
    "soc",
    new vscode.ProcessExecution(python(), args, { cwd: repoRoot() })
  );
  task.problemMatchers = ["$gcc"];
  task.presentationOptions = { reveal: vscode.TaskRevealKind.Always, clear: true };
  return vscode.tasks.executeTask(task);
}
