# SMGP V3.0 协议测试工具

基于 C + 原生 Win32 SDK 的 SMGP V3.0 协议调试工具，单 EXE、绿色、体积小。支持客户端/服务端双模式与自定义 Mock 规则。

## 编译

### Zig cc（无需单独安装 MinGW/MSVC，已验证）

```
pip install ziglang
build\build_zig.bat
```

产物：`smgp_tester.exe`（约 134 KB，仅依赖系统 DLL）。

### MinGW-w64

```
build\build_mingw.bat
```

需要 `gcc` 在 PATH 中（MinGW-w64）。产物：`smgp_tester.exe`。

### MSVC

在 “Developer Command Prompt for VS” 中运行：

```
build\build_msvc.bat
```

产物：`smgp_tester.exe`。

## 使用

1. 在“连接/服务端”页选择模式：
   - 客户端：填远端 IP/端口（默认 127.0.0.1:8890），点“连接 / 开始监听”，勾选“自动登录”会自动发送 Login。
   - 服务端：填本地 IP/端口，点“连接 / 开始监听”开始监听。
2. “报文构造”页选择命令，字段按协议表自动生成；可在“原始十六进制”模式直接编辑字节串发送畸形包。
3. “报文监视”页查看收发的十六进制与字段解析；请求/应答按 SequenceID 配对显示。
4. “Mock 规则”页自定义匹配条件与动作（应答/丢弃/延迟/篡改/主动下发/断链），规则保存到 `smgp_mock.ini`。
5. “配置/选项”页切换字节序、PacketLength 自动重算、补位方式等；配置保存到 `smgp_config.ini`。
6. 自测：开两个实例，一个服务端监听 8890，一个客户端连接 127.0.0.1:8890，即可完成 Login→Submit→应答→Deliver→ActiveTest→Exit 全流程。

## 目录

- `src/main.c`：入口、窗口过程、菜单/工具栏/状态栏、日志与报文记录
- `src/core/`：协议定义、表驱动字段描述、编解码、MD5 鉴权、状态报告
- `src/net/`：Winsock2 会话、WSAAsyncSelect 事件、可连接/监听/收发
- `src/mock/`：Mock 规则匹配与动作执行、INI 持久化
- `src/ui/`：各功能页与对话框
- `res/`：资源脚本与控件 ID
- `docs/`（上一级）：方案与 UI 设计文档

## 说明

- MD5 使用系统 CryptoAPI，不需第三方库。
- 整数字节序默认大端（网络序），可在配置页切换。
- Octet String 默认右补 0x00，可在配置页切换。
- 仅依赖系统 DLL：`ws2_32`、`comctl32`、`comdlg32`、`advapi32`、`crypt32`、`gdi32`、`user32`、`kernel32`、`shell32`。
