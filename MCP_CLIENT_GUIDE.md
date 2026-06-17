# SecureTXT MCP Client Guide

`SecureTXT` 提供了一个可供外部 AI 客户端直接连接的 MCP Server：

- 可执行文件：`build/dist/Release/SecureTxtMcpServer.exe`
- 连接模式：`stdio` / `http`

## 快速配置

大多数支持 MCP 的 AI 客户端都可以使用下面这种配置：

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

## HTTP 模式

如果客户端走的是 HTTP / JSON 配置，也可以直接把服务端以 HTTP 模式启动：

```powershell
E:\.Net\安全开发\SecureTXT\build\dist\Release\SecureTxtMcpServer.exe --http --host 127.0.0.1 --port 8765
```

然后客户端可使用这种 JSON：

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

如果客户端就是更简单的 URL 风格，也可以理解成：

```json
{
  "name": "securetxt-http",
  "type": "http",
  "url": "http://127.0.0.1:8765/mcp"
}
```

HTTP 附加接口：

- `GET /health`
- `GET /tools`
- `POST /mcp`

## HTTP JSON-RPC 示例

### initialize

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "initialize",
  "params": {}
}
```

### tools/list

```json
{
  "jsonrpc": "2.0",
  "id": 2,
  "method": "tools/list",
  "params": {}
}
```

### tools/call

```json
{
  "jsonrpc": "2.0",
  "id": 3,
  "method": "tools/call",
  "params": {
    "name": "securetxt_read_content",
    "arguments": {
      "filePath": "E:\\Docs\\note.detxt"
    }
  }
}
```

## 直接测试 HTTP

### 1. 健康检查

```powershell
curl http://127.0.0.1:8765/health
```

### 2. 读取工具列表

```powershell
curl http://127.0.0.1:8765/tools
```

### 3. `initialize`

```powershell
curl -X POST http://127.0.0.1:8765/mcp ^
  -H "Content-Type: application/json" ^
  -d "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}"
```

### 4. `tools/list`

```powershell
curl -X POST http://127.0.0.1:8765/mcp ^
  -H "Content-Type: application/json" ^
  -d "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\",\"params\":{}}"
```

### 5. 读取加密文档

```powershell
curl -X POST http://127.0.0.1:8765/mcp ^
  -H "Content-Type: application/json" ^
  -d "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"securetxt_read_content\",\"arguments\":{\"filePath\":\"E:\\\\Docs\\\\note.detxt\"}}}"
```

### 6. 搜索文档内容

```powershell
curl -X POST http://127.0.0.1:8765/mcp ^
  -H "Content-Type: application/json" ^
  -d "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"securetxt_search\",\"arguments\":{\"filePath\":\"E:\\\\Docs\\\\note.detxt\",\"query\":\"test\",\"caseSensitive\":false}}}"
```

### 7. 替换并回写

```powershell
curl -X POST http://127.0.0.1:8765/mcp ^
  -H "Content-Type: application/json" ^
  -d "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"securetxt_replace\",\"arguments\":{\"filePath\":\"E:\\\\Docs\\\\note.detxt\",\"find\":\"old\",\"replacement\":\"new\",\"writeBack\":true}}}"
```

### 8. 应用格式并回写

```powershell
curl -X POST http://127.0.0.1:8765/mcp ^
  -H "Content-Type: application/json" ^
  -d "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"tools/call\",\"params\":{\"name\":\"securetxt_format\",\"arguments\":{\"filePath\":\"E:\\\\Docs\\\\note.demd\",\"action\":\"标题 1\",\"writeBack\":true}}}"
```

## 推荐接入顺序

如果是自己对接客户端，建议按这个顺序验证：

1. 启动 `SecureTxtMcpServer.exe --http --host 127.0.0.1 --port 8765`
2. 访问 `GET /health`
3. 调用 `initialize`
4. 调用 `tools/list`
5. 再调用具体 `tools/call`

## 常见说明

- `securetxt_read_content`、`securetxt_read_lines`、`securetxt_search`、`securetxt_replace`、`securetxt_format` 都支持 `filePath`
- 如果不传 `password`，服务端会优先尝试内置密钥
- 如果目标文件不是内置密钥加密，请显式传入 `password`
- `writeBack: true` 表示会把修改重新加密写回文件
- `algorithm` 只在保存或回写时需要显式指定；未指定时会优先沿用原文件算法

## 常见客户端 JSON

下面这些示例基于当前公开文档整理：

- Cherry Studio 文档说明 MCP 服务器可以手动添加，核心字段包括 `Name`、`Type`、`Command`、`Arguments`
- Cline 文档说明其配置文件使用 `mcpServers` JSON，支持 `stdio`，也支持远程 `http`
- Anthropic Claude Code 文档给出了 `.mcp.json` 的 `mcpServers` 结构示例

来源：

- [Cherry Studio MCP 配置文档](https://docs.cherry-ai.com/advanced-basic/mcp/config)
- [Cline Configuration](https://docs.cline.bot/cline-cli/configuration)
- [Claude Code MCP](https://docs.anthropic.com/en/docs/claude-code/mcp)

### Claude Code `.mcp.json`

项目根目录可放：

```json
{
  "mcpServers": {
    "securetxt": {
      "command": "E:\\.Net\\安全开发\\SecureTXT\\build\\dist\\Release\\SecureTxtMcpServer.exe",
      "args": [
        "--stdio"
      ],
      "env": {}
    }
  }
}
```

如果你要走 HTTP，可按 Claude Code 文档中的远程地址风格写成：

```json
{
  "mcpServers": {
    "securetxt-http": {
      "type": "http",
      "url": "http://127.0.0.1:8765/mcp"
    }
  }
}
```

说明：这里的 HTTP 写法是根据 Claude Code 文档里对远程 URL 型配置的结构推导出来的；如果你的本地版本只接受 `sse/http` 中某一种命名，以客户端实际校验为准。

### Cline `cline_mcp_settings.json`

```json
{
  "mcpServers": {
    "securetxt": {
      "command": "E:\\.Net\\安全开发\\SecureTXT\\build\\dist\\Release\\SecureTxtMcpServer.exe",
      "args": [
        "--stdio"
      ],
      "env": {},
      "disabled": false
    }
  }
}
```

HTTP 版本：

```json
{
  "mcpServers": {
    "securetxt-http": {
      "type": "http",
      "url": "http://127.0.0.1:8765/mcp",
      "disabled": false
    }
  }
}
```

### Cherry Studio

Cherry Studio 当前公开文档重点展示的是界面里手动填写：

- 名称：`securetxt`
- 类型：`STDIO`
- 命令：`E:\.Net\安全开发\SecureTXT\build\dist\Release\SecureTxtMcpServer.exe`
- 参数：`--stdio`

如果你使用的是支持导入 JSON 的构建版本，可以先尝试：

```json
{
  "name": "securetxt",
  "type": "STDIO",
  "command": "E:\\.Net\\安全开发\\SecureTXT\\build\\dist\\Release\\SecureTxtMcpServer.exe",
  "args": [
    "--stdio"
  ]
}
```

说明：Cherry Studio 官方文档页面主要描述的是 GUI 填写项，没有在该页面给出统一导入 JSON schema；所以上面这份更适合作为字段映射参考。

## 返回结果 JSON 示例

### `initialize` 返回

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "result": {
    "protocolVersion": "2024-11-05",
    "capabilities": {
      "tools": {
        "listChanged": false
      }
    },
    "serverInfo": {
      "name": "SecureTXT MCP",
      "version": "0.1.0"
    }
  }
}
```

### `tools/list` 返回结构

```json
{
  "jsonrpc": "2.0",
  "id": 2,
  "result": {
    "tools": [
      {
        "name": "securetxt_new_file",
        "description": "Create a new SecureTXT document template.",
        "inputSchema": {
          "type": "object",
          "properties": {
            "title": {
              "type": "string",
              "description": "Document title."
            },
            "kind": {
              "type": "string",
              "description": "Document type: plain, rich, or markdown."
            }
          }
        }
      }
    ]
  }
}
```

### `securetxt_read_content` 成功返回

```json
{
  "jsonrpc": "2.0",
  "id": 3,
  "result": {
    "content": [
      {
        "type": "text",
        "text": "{\n  \"title\": \"note\",\n  \"kind\": \"plain\",\n  \"algorithm\": \"AES-256-CBC\",\n  \"content\": \"hello\"\n}"
      }
    ],
    "structuredContent": {
      "title": "note",
      "kind": "plain",
      "algorithm": "AES-256-CBC",
      "content": "hello"
    },
    "isError": false
  }
}
```

### 失败返回

```json
{
  "jsonrpc": "2.0",
  "id": 4,
  "result": {
    "content": [
      {
        "type": "text",
        "text": "filePath is required."
      }
    ],
    "isError": true
  }
}
```

如果客户端要求工作目录，也可以补充：

```json
{
  "mcpServers": {
    "securetxt": {
      "command": "E:\\.Net\\安全开发\\SecureTXT\\build\\dist\\Release\\SecureTxtMcpServer.exe",
      "args": [
        "--stdio"
      ],
      "cwd": "E:\\.Net\\安全开发\\SecureTXT\\build\\dist\\Release"
    }
  }
}
```

## 可用工具

当前 MCP Server 暴露了这些工具：

- `securetxt_new_file`
  新建文档模板，支持 `plain` / `rich` / `markdown`
- `securetxt_detect_file_type`
  根据路径和扩展名识别文件类型
- `securetxt_decrypt_read`
  解密并读取加密文档
- `securetxt_encrypt_save`
  加密并保存文档
- `securetxt_read_content`
  读取完整文档内容
- `securetxt_read_lines`
  按行读取文档内容
- `securetxt_search`
  搜索文档内容
- `securetxt_replace`
  替换文档内容，可选择仅预览或直接回写
- `securetxt_format`
  对内容进行 Markdown/文本格式化，可选择仅预览或直接回写

## 密钥策略

- 如果工具调用里没有传 `password`，Server 会优先尝试内置密钥
- 当前内置密钥与主程序保持一致
- 如果目标文件不是内置密钥加密，请在工具参数中显式提供 `password`

## 常用参数示例

### 1. 读取加密文档

```json
{
  "name": "securetxt_decrypt_read",
  "arguments": {
    "filePath": "E:\\Docs\\note.detxt"
  }
}
```

### 2. 保存 Markdown 文档

```json
{
  "name": "securetxt_encrypt_save",
  "arguments": {
    "filePath": "E:\\Docs\\plan.demd",
    "title": "plan",
    "kind": "markdown",
    "content": "# Plan\n\n- item 1\n- item 2",
    "algorithm": "ChaCha20-Poly1305"
  }
}
```

### 3. 搜索内容

```json
{
  "name": "securetxt_search",
  "arguments": {
    "filePath": "E:\\Docs\\plan.demd",
    "query": "item",
    "caseSensitive": false
  }
}
```

### 4. 替换并回写

```json
{
  "name": "securetxt_replace",
  "arguments": {
    "filePath": "E:\\Docs\\plan.demd",
    "find": "item",
    "replacement": "task",
    "writeBack": true
  }
}
```

### 5. 应用格式并回写

```json
{
  "name": "securetxt_format",
  "arguments": {
    "filePath": "E:\\Docs\\plan.demd",
    "action": "标题 1",
    "writeBack": true
  }
}
```

## `securetxt_format` 支持的动作

- `加粗`
- `斜体`
- `下划线`
- `标题 1` 到 `标题 6`
- `引用`
- `无序列表`
- `有序列表`
- `任务列表`
- `链接`
- `行内代码`
- `代码块`
- `高亮`
- `上标`
- `下标`
- `注释`
- `公式块`
- `删除线`
- `分割线`
- `表格`
- `脚注`
- `内容目录`
- `YAML Front Matter`

## 说明

- `SecureTxtMcpServer.exe` 当前走标准输入输出协议，适合本地 AI 客户端直接拉起
- 也支持 HTTP 模式，适合使用 URL 配置的客户端
- 如果你更新了主程序和加密算法，请同步使用同目录下最新的 `SecureTxtCrypto.dll` 与 `SecureTxtMcp.dll`
