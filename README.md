# MountainsLab 11 便携独立版（VS2022 C++17 + MFC + OpenGL 3.3）

本仓库为 **完全独立可移植源码版本（Portable Edition）**，不依赖任何第三方收费控件库、加密狗或原版安装目录。

---

## 环境要求（全新电脑拉取编译）

- **操作系统**：Windows 10 / Windows 11 (x64)
- **开发工具**：Visual Studio 2022（Community / Professional / Enterprise / BuildTools 均可，任意安装盘符，脚本通过 `vswhere.exe` 自动探测）
  - 安装工作负载：**使用 C++ 的桌面开发（Desktop development with C++）**
  - 在「单个组件（Individual components）」中勾选：**适用于最新 v143 生成工具的 C++ MFC (x86 和 x64)**（`C++ MFC for latest v143 build tools (x86 & x64)`）

---

## 一键编译与打包

在仓库根目录直接双击运行或在命令行执行：

```bat
build_portable.bat
```

脚本会自动完成以下工作：
1. 自动探测本机 VS2022 路径并加载 x64 Release 编译环境（无需手动运行 Developer Command Prompt）；
2. 编译纯 C++17 计算核心 DLL（`mountains_cpp_ref.dll`）、资源文件、2D/3D OpenGL 渲染器及纯 MFC Ribbon 主程序（`MountainsLab11_Portable.exe`）；
3. 自动定位并拷贝 VC++/MFC x64 运行库 DLL、离线高分图标资产（`assets\`）与全部内置计量样本（`samples\`）；
4. 输出到 `dist\MountainsLab_Portable\` 并自动压缩生成免安装分发布包 `dist\MountainsLab_Portable.zip`。

---

## 全量自检命令（51 项检验）

在任意包含运行库/系统基础环境的目录下运行：

```bat
dist\MountainsLab_Portable\MountainsLab11_Portable.exe --self-test
```

包含 ISO 25178 / 4287 / 16610 / 5436-1 / 12085 算法验证、Ribbon 按钮审计、DPI 缩放（100% / 150% / 200%）校验、3D 灯光与性能帧率基准以及 GDI/USER 句柄零泄漏验证；全部通过后退出码为 `0` 并输出 `PORTABLE SELF-TEST SUMMARY: ALL PASS`。

---

## 上传私有 GitHub 仓库指令

```bat
git remote add origin <你的私有仓库_URL>
git push -u origin main
```
