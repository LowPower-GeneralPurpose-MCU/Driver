import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";
import { tool } from "../core/workspace";
import { python, baud } from "../core/settings";
import { readConfig, projectDir } from "../core/project";
import { runTool } from "../services/tasks";

export async function flash(): Promise<void> {
  const dir = await projectDir();
  if (!dir) {
    return;
  }
  const config = readConfig(dir);
  if (config.boot !== "sd") {
    void vscode.window.showErrorMessage("SD flash is disabled for ROM-linked projects.");
    return;
  }
  const imagePath = path.join(dir, "build", "firmware.img");
  if (!fs.existsSync(imagePath)) {
    void vscode.window.showErrorMessage("firmware.img is missing. Run SoC: Build first.");
    return;
  }
  const proceed = await vscode.window.showWarningMessage(
    "The FPGA SD socket is not validated. This writes a file you choose and refuses the Kria system card. Physical disks stay blocked.",
    { modal: true },
    "Continue"
  );
  if (proceed !== "Continue") {
    return;
  }
  const device = await vscode.window.showInputBox({ prompt: "File path that will receive the image" });
  if (!device) {
    return;
  }
  const confirm = await vscode.window.showInputBox({ prompt: "Type the same path to confirm" });
  if (confirm !== device) {
    void vscode.window.showErrorMessage("Confirmation did not match the device path. Nothing was written.");
    return;
  }
  await runTool("SoC: Flash SD Card", dir, [
    tool("soc-flash.py"),
    "--device", device,
    "--confirm", device,
    "--image", imagePath,
    "--board", config.board,
    "--initialize",
  ]);
}

export async function monitor(): Promise<void> {
  const configured = vscode.workspace.getConfiguration("soc").get("serialPort", "");
  const port = await vscode.window.showInputBox({
    prompt: "Serial port",
    value: configured,
    placeHolder: "COM5",
  });
  if (!port) {
    return;
  }
  const rate = await vscode.window.showQuickPick(["115200", "57600", "9600"], {
    placeHolder: `Baud rate (setting: ${baud()})`,
  });
  if (!rate) {
    return;
  }
  const target = vscode.workspace.workspaceFolders?.length
    ? vscode.ConfigurationTarget.Workspace
    : vscode.ConfigurationTarget.Global;
  await vscode.workspace.getConfiguration("soc").update("serialPort", port, target);
  const term = vscode.window.createTerminal({ name: "SoC UART" });
  term.show();
  term.sendText(`${python()} "${tool("soc-monitor.py")}" --port ${port} --baud ${rate}`);
}
