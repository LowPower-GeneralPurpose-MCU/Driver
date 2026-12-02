# RISC-V SoC IDE

VS Code extension and firmware tools for the custom RISC-V SoC, with KV260
and ASIC board configurations. Applications use C or C++ and the included SDK.

## Requirements

- VS Code 1.85 or later
- Python 3.12 or later, available as `python`
- Node.js with npm to build the extension from source
- Internet access for the initial toolchain download, or an official offline archive

## Start the IDE

Clone the repository and run these commands from its root:

```sh
cd ide/vscode-extension
npm ci
npm run compile
cd ../..
code --extensionDevelopmentPath=./ide/vscode-extension .
```

On Windows PowerShell, use `npm.cmd` if the execution policy blocks `npm`.
The last command opens a VS Code window with the extension loaded. Keep the
repository open in that window. Run the same `code` command to start it again.

## Install the compiler

Press `Ctrl+Shift+P` and run **SoC: Install Toolchain**. The extension installs
xPack RISC-V GCC 14.2.0-3 under `~/.soc/toolchains` and verifies its SHA-256.
It does not require administrator rights or PATH changes.

If Python is not found, set `soc.python` in VS Code Settings to its executable
path. To use an existing compiler, set `soc.toolchain` to the RISC-V GCC
executable path or prefix.

For offline installation, run from the repository root:

```sh
python tools/soc-toolchain.py install --archive <official-archive-path>
```

## Create and build an application

1. Run **SoC: New Project** from the Command Palette.
2. Choose a project name, board, template and boot mode.
3. Select a parent folder inside this repository, such as `examples`.
4. Edit the files in `src/` and `inc/`.
5. Keep a project source file open and press `Ctrl+Alt+B`, or run **SoC: Build**.

Build output is written to the project's `build/` directory:

- `firmware.elf`: linked firmware and debug information
- `firmware.bin`: raw binary
- `firmware.img`: SD boot image, produced only for `sd` boot mode

Use **SoC: Configure Pins** to generate pin initialization and **SoC: Open
Serial Monitor** to select a serial port and baud rate. The default is 115200.
Physical SD writes are currently blocked by the extension. Hardware JTAG attach
has not been verified.

## Build without VS Code

```sh
python tools/soc-toolchain.py install
python tools/soc-build.py --project examples/gpio_blink
python tools/soc-build.py --project examples/gpio_blink --clean
```

To select another compiler, pass `--cross <compiler-path-or-prefix>` to
`soc-build.py` or set `SOC_CROSS_COMPILE`.
