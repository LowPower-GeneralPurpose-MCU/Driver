import * as vscode from "vscode";
import { installToolchain, initializeToolchain } from "./services/toolchain";
import { createProject, newFile, configureProject } from "./commands/project";
import { onTaskEnd, build, rebuild, image } from "./commands/build";
import { flash, monitor } from "./commands/device";
import { configurePins, showClock } from "./commands/board";
import { startDebug } from "./commands/debug";
import { ProjectView } from "./ui/projectView";

export function activate(context: vscode.ExtensionContext): void {
  initializeToolchain(context);
  const view = new ProjectView();
  const register = (id: string, action: () => Promise<void>): void => {
    context.subscriptions.push(vscode.commands.registerCommand(id, async () => {
      try {
        await action();
        view.refresh();
      } catch (error) {
        void vscode.window.showErrorMessage(error instanceof Error ? error.message : String(error));
      }
    }));
  };
  context.subscriptions.push(
    view,
    vscode.window.onDidChangeActiveTextEditor(() => view.refresh()),
    vscode.tasks.onDidEndTaskProcess(event => {
      if (event.execution.task.definition.type === "soc") {
        view.refresh();
        onTaskEnd(event);
      }
    }),
    vscode.commands.registerCommand("soc.gettingStarted", () => {
      void vscode.commands.executeCommand("workbench.action.openWalkthrough", "local.soc-ide#soc.start", false);
    })
  );
  register("soc.newProject", createProject);
  register("soc.installToolchain", installToolchain);
  register("soc.newFile", newFile);
  register("soc.configure", configureProject);
  register("soc.build", () => build(false));
  register("soc.rebuild", rebuild);
  register("soc.clean", () => build(true));
  register("soc.image", image);
  register("soc.flash", flash);
  register("soc.monitor", monitor);
  register("soc.pins", configurePins);
  register("soc.clock", showClock);
  register("soc.debug", startDebug);
  view.refresh();
}
