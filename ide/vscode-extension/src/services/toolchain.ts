import * as vscode from "vscode";
import { execFile, spawn } from "child_process";
import { promisify } from "util";
import { repoRoot, tool } from "../core/workspace";
import { python } from "../core/settings";

let toolchainOutput: vscode.OutputChannel;

let installation: Promise<void> | undefined;

export async function installToolchain(): Promise<void> {
  if (installation) {
    return installation;
  }
  installation = Promise.resolve(vscode.window.withProgress({
    location: vscode.ProgressLocation.Notification,
    title: "Installing RISC-V toolchain (download may take several minutes)",
  }, async () => {
    const output = toolchainOutput;
    output.show(true);
    await new Promise<void>((resolve, reject) => {
      const child = spawn(python(), [tool("soc-toolchain.py"), "install"], { cwd: repoRoot(), windowsHide: true });
      child.stdout.on("data", data => output.append(data.toString()));
      child.stderr.on("data", data => output.append(data.toString()));
      child.on("error", reject);
      child.on("close", code => code === 0 ? resolve() : reject(new Error("Toolchain installation failed. See SoC Toolchain output.")));
    });
    void vscode.window.showInformationMessage("RISC-V toolchain installed. You can build now.");
  }));
  try {
    await installation;
  } finally {
    installation = undefined;
  }
}

export async function ensureToolchain(): Promise<string> {
  const configured = vscode.workspace.getConfiguration("soc").get<string>("toolchain", "").trim();
  const args = [tool("soc-toolchain.py"), "resolve", ...(configured ? ["--cross", configured] : [])];
  const resolve = async (): Promise<string> => {
    const result = await promisify(execFile)(python(), args, { cwd: repoRoot(), windowsHide: true, timeout: 90000 });
    return result.stdout.trim();
  };
  try {
    return await resolve();
  } catch (error) {
    if (configured || process.env.SOC_CROSS_COMPILE) {
      throw new Error(`Configured toolchain is unavailable or incompatible. Check soc.toolchain / SOC_CROSS_COMPILE. ${String(error)}`);
    }
    const choice = await vscode.window.showWarningMessage(
      "A working RISC-V toolchain is required. Download and install xPack GCC 14.2.0-3?",
      "Install Toolchain", "Configure Existing Toolchain"
    );
    if (choice === "Configure Existing Toolchain") {
      await vscode.commands.executeCommand("workbench.action.openSettings", "soc.toolchain");
      throw new Error("Set soc.toolchain to your RISC-V gcc executable, then build again.");
    }
    if (choice !== "Install Toolchain") {
      throw new Error("Build cancelled: toolchain setup is required.");
    }
    await installToolchain();
    return resolve();
  }
}

export function initializeToolchain(context: vscode.ExtensionContext): void {
  toolchainOutput = vscode.window.createOutputChannel("SoC Toolchain");
  context.subscriptions.push(toolchainOutput);
}
