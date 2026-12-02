import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";
import { readConfig, projectFromEditor } from "../core/project";

class ProjectItem extends vscode.TreeItem {
  constructor(
    label: string,
    description: string | undefined,
    collapsible: vscode.TreeItemCollapsibleState,
    icon: string,
    command?: vscode.Command
  ) {
    super(label, collapsible);
    this.description = description;
    this.iconPath = new vscode.ThemeIcon(icon);
    this.command = command;
  }
}

class ProjectTree implements vscode.TreeDataProvider<ProjectItem> {
  private readonly change = new vscode.EventEmitter<ProjectItem | undefined>();
  readonly onDidChangeTreeData = this.change.event;

  dispose(): void {
    this.change.dispose();
  }

  refresh(): void {
    this.change.fire(undefined);
  }

  getTreeItem(element: ProjectItem): vscode.TreeItem {
    return element;
  }

  getChildren(): ProjectItem[] {
    const dir = projectFromEditor();
    if (!dir) {
      return [new ProjectItem(
        "No SoC project open",
        "Create one to build firmware.img",
        vscode.TreeItemCollapsibleState.None,
        "folder",
        { command: "soc.newProject", title: "New Project" }
      )];
    }
    const config = readConfig(dir);
    const items = [
      new ProjectItem(config.name, dir, vscode.TreeItemCollapsibleState.None, "folder-opened"),
      new ProjectItem("Board", config.board, vscode.TreeItemCollapsibleState.None, "circuit-board", {
        command: "soc.configure",
        title: "Configure",
      }),
      new ProjectItem("Boot", config.boot, vscode.TreeItemCollapsibleState.None, "rocket"),
    ];
    for (const name of ["firmware.elf", "firmware.bin", "firmware.img"]) {
      const file = path.join(dir, "build", name);
      if (!fs.existsSync(file)) {
        continue;
      }
      const uri = vscode.Uri.file(file);
      items.push(new ProjectItem(name, "build", vscode.TreeItemCollapsibleState.None, "file-binary", {
        command: "revealFileInOS",
        title: "Show in Explorer",
        arguments: [uri],
      }));
    }
    return items;
  }
}

export class ProjectView implements vscode.Disposable {
  private readonly tree = new ProjectTree();
  private readonly status = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Left, 100);
  private readonly registration = vscode.window.registerTreeDataProvider("soc.project", this.tree);

  constructor() {
    this.status.command = "soc.build";
  }

  refresh(): void {
    const dir = projectFromEditor();
    if (!dir) {
      this.status.hide();
    } else {
      const config = readConfig(dir);
      this.status.text = `$(circuit-board) ${config.name} · ${config.board}`;
      this.status.tooltip = "SoC: Build";
      this.status.show();
    }
    this.tree.refresh();
  }

  dispose(): void {
    this.registration.dispose();
    this.status.dispose();
    this.tree.dispose();
  }
}
