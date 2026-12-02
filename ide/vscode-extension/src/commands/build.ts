import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";
import { tool } from "../core/workspace";
import { readConfig, projectDir } from "../core/project";
import { runTool } from "../services/tasks";

export function onTaskEnd(event: vscode.TaskProcessEndEvent): void {
  const definition = event.execution.task.definition;
  if (definition.type !== "soc") {
    return;
  }
  const project = typeof definition.project === "string" ? definition.project : "";
  const name = event.execution.task.name;
  if (event.exitCode === 0 && (name === "SoC: Build" || name === "SoC: Generate Firmware Image")) {
    const image = path.join(project, "build", "firmware.img");
    const produced = fs.existsSync(image) ? image : path.join(project, "build", "firmware.elf");
    void vscode.window.showInformationMessage(`Build finished: ${produced}`);
  } else if (event.exitCode === 2) {
    void vscode.window.showErrorMessage("Build blocked. A RISC-V gcc with rv32im_zicsr/ilp32 was not found.");
  } else if (event.exitCode !== 0 && event.exitCode !== undefined) {
    void vscode.window.showErrorMessage(`${name} failed. See the Terminal and Problems panel.`);
  }
}

export async function build(clean: boolean): Promise<void> {
  const dir = await projectDir();
  if (!dir) {
    return;
  }
  const args = [tool("soc-build.py"), "--project", dir];
  if (clean) {
    args.push("--clean");
  }
  await runTool(clean ? "SoC: Clean" : "SoC: Build", dir, args);
}

export async function rebuild(): Promise<void> {
  const dir = await projectDir();
  if (!dir) {
    return;
  }
  const clean = await runTool("SoC: Clean", dir, [tool("soc-build.py"), "--project", dir, "--clean"]);
  const done = vscode.tasks.onDidEndTaskProcess((event) => {
    if (event.execution !== clean) {
      return;
    }
    done.dispose();
    if (event.exitCode === 0) {
      void runTool("SoC: Build", dir, [tool("soc-build.py"), "--project", dir]).catch(error => {
        void vscode.window.showErrorMessage(String(error));
      });
    }
  });
}

export async function image(): Promise<void> {
  const dir = await projectDir();
  if (!dir) {
    return;
  }
  const config = readConfig(dir);
  if (config.boot !== "sd") {
    void vscode.window.showWarningMessage("This project links into ROM. A firmware.img is not produced.");
    return;
  }
  await runTool("SoC: Generate Firmware Image", dir, [tool("soc-build.py"), "--project", dir]);
}
