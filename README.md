# SecureTXT

基于 Qt5 Widgets 的 `SecureTXT` 安全记事本工程。

当前版本已实现：

- 普通文本 / 富文本 / Markdown 三种文档模式
- Markdown 实时预览
- 多算法文件级加密：`AES-256-CBC`、`ChaCha20`、`AES-256-CTR`、`ChaCha20-Poly1305`
- 统一加密后缀：`.detxt`、`.demd`
- 多标签编辑、查找替换、字体/缩放、Markdown 快捷操作
- 打开文件夹、普通文本文件导入、批量导入并批量加密
- 设置界面
- 外部 AI 可连接的 MCP Server
- 模块拆分：`SecureTxtCrypto`、`SecureTxtMcp`、`SecureTxtMcpServer`

## 构建

要求：

- Qt5 Widgets
- OpenSSL
- CMake 3.16+

示例：

```powershell
cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH=C:/Qt/5.15.2/msvc2019_64
cmake --build build --config Release
```

也可以直接使用项目自带脚本，脚本会自动使用临时盘符规避中文路径下的 Qt AUTOGEN/构建问题：

```powershell
.\build-securetxt.ps1
```

`Release` 构建完成后会自动调用 `windeployqt`，并把 Qt 运行时组件与 OpenSSL DLL 复制到生成目录。

## 输出目录说明

- `build/dist/Release`：干净的运行目录，只保留程序运行所需文件
- `SecureTXT-Release`：自动生成的发布目录，位于 `build` 的上一级，可直接分发
- `build/artifacts/Release`：链接库、导入库等构建产物

日常运行请使用：

- `build/dist/Release/SecureTXT.exe`
- `build/dist/Release/SecureTxtMcpServer.exe`

当前已对 Qt 运行时做最小化裁剪，仅保留：

- `platforms/qwindows.dll`
- `styles/qwindowsvistastyle.dll`
- 核心 Qt DLL：`Qt5Core.dll`、`Qt5Gui.dll`、`Qt5Widgets.dll`
- OpenGL 运行时：`libEGL.dll`、`libGLESv2.dll`
- OpenSSL 运行时：`libssl-3-x64.dll`、`libcrypto-3-x64.dll`

已移除当前版本未使用的：

- `iconengines`
- `imageformats`
- `Qt5Svg.dll`

## 文件格式

- 普通文本 / 富文本保存为 `.detxt`
- Markdown 保存为 `.demd`
- 文件内容采用自定义容器格式
- 当前版本已经避免把标题、类型、哈希等业务元数据明文暴露到文件正文中

## MCP Server

`SecureTXT` 现在提供一个可供外部 AI 客户端直接连接的 MCP Server：

- 可执行文件：`build/dist/Release/SecureTxtMcpServer.exe`
- 连接方式：`stdio` / `http`

最简配置示例：

```json
{
  "mcpServers": {
    "securetxt": {
      "command": "E:\\.Net\\安全开发\\SecureTXT\\build\\dist\\Release\\SecureTxtMcpServer.exe",
      "args": [
        "--stdio"
      ]
    }
  }
}
```

HTTP 模式启动示例：

```powershell
build\\dist\\Release\\SecureTxtMcpServer.exe --http --host 127.0.0.1 --port 8765
```

HTTP JSON 示例：

```json
{
  "mcpServers": {
    "securetxt-http": {
      "transport": {
        "type": "http",
        "url": "http://127.0.0.1:8765/mcp"
      }
    }
  }
}
```

完整接入说明见：

- [MCP_CLIENT_GUIDE.md](E:\.Net\安全开发\SecureTXT\MCP_CLIENT_GUIDE.md)
- [examples/mcp](E:\.Net\安全开发\SecureTXT\examples\mcp)

## 后续扩展

- 继续增强 Markdown 编辑体验
- 进一步扩展 MCP 工具与客户端兼容说明
- TODO: 继续扩展更多可导入文件类型支持
- 细化发布目录裁剪和打包
