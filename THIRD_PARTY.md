# HandleX 1.0.0 · 版权、修改与对应源码

HandleX is free software under the GNU General Public License, version 3 or, at your option, any later version (SPDX `GPL-3.0-or-later`). It is provided without warranty. See [LICENSE](LICENSE). Individual components retain their respective terms.

## HandleX 与 AntiMicroX

Copyright © 2026 HandleX contributors. Derived from [AntiMicroX 3.6.2](https://github.com/AntiMicroX/antimicrox/tree/3.6.2), including work by Travis Nickles, Jagoda Górska, Paweł Kotiuk, and other AntiMicro and AntiMicroX contributors. Original author and copyright notices remain in the sources.

**修改声明 · 2026-12-12**　此版本由 HandleX 维护者基于 AntiMicroX 3.6.2 修改。改动涉及 Windows 便携启动、映射工作区、配置读写、布局、摇杆径向曲线、扳机滚动、编辑保护、设备重连、托盘及构建脚本。它是独立发行的衍生版本。

- [HandleX v1.0.0 对应源码](https://github.com/tachibana-01/HandleX/tree/v1.0.0) 包含应用源文件、资源、启动器、SDL 修改和构建脚本。构建方式见 [README](README.md)。
- [同版 Release](https://github.com/tachibana-01/HandleX/releases/tag/v1.0.0) 同时提供 HandleX 源码、SDL 原始源码包、Qt 对应源码和便携程序。使用 SDL 原始包与仓库中的补丁可还原本版 SDL。下列第三方文本随源代码和便携程序一同分发。

## 运行组件

| 组件 | 修改情况、来源和许可 |
| --- | --- |
| [SDL 2.32.10](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) | Copyright © 1997–2025 Sam Lantinga. **Modified for HandleX on 2026-12-12**. `sdl/direwolf4.patch` changes controller identification, Windows HID/XUSB input, extra buttons, link reporting and recovery. [zlib](licenses/SDL2-Zlib.txt) · [additional notices](licenses/SDL2-third-party.txt) |
| [SDL GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) | Windows mapping database from AntiMicroX 3.6.2. [zlib](licenses/SDL-GameControllerDB.txt) |
| [Qt 6.10.1](https://download.qt.io/archive/qt/6.10/6.10.1/submodules/) | Unmodified Qt Core, Gui, Widgets, Network and Windows platform plugin, dynamically linked under [LGPL v3](licenses/Qt-LGPL-3.0.txt). Qt entry point, translations, other components and copyrights are listed in [Qt notices](licenses/Qt-third-party.txt). |
| [GCC 13.1.0](https://gcc.gnu.org/releases.html) and [MinGW-w64](https://www.mingw-w64.org/) | libgcc and libstdc++ use GPL v3 with the [GCC Runtime Library Exception](licenses/GCC-Runtime-Exception.txt). [MinGW-w64 runtime](licenses/COPYING.MinGW-w64-runtime.txt) · [winpthreads](licenses/Winpthreads.txt) |
| Artwork | Original HandleX mark and controls. Upstream artwork includes Mist, Oxygen and the Freepik icon from Flaticon. See [credits](licenses/Icons.txt), [LGPL v2.1](licenses/LGPL-2.1.txt) and [LGPL v3](licenses/Qt-LGPL-3.0.txt). |

可用 ABI 兼容的 Qt 构建替换 `runtime/HandleX/bin/` 下的 Qt DLL 及 `platforms/qwindows.dll`，也可为调试这些修改进行逆向工程。对应的 Qt 源码附件是 `qtbase-everywhere-src-6.10.1.tar.xz` 与 `qttranslations-everywhere-src-6.10.1.tar.xz`。Qt 的构建工具和编译器无需随程序安装。

## 依赖源码校验

| 文件 | SHA-256 |
| --- | --- |
| SDL2-2.32.10.tar.gz | `5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165` |
| qtbase-everywhere-src-6.10.1.tar.xz | `5a6226f7e23db51fdc3223121eba53f3f5447cf0cc4d6cb82a3a2df7a65d265d` |
| qttranslations-everywhere-src-6.10.1.tar.xz | `8e49a2df88a12c376a479ae7bd272a91cf57ebb4e7c0cf7341b3565df99d2314` |
