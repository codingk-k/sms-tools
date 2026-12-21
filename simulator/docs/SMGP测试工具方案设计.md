# SMGP V3.0 协议测试工具方案设计

版本：v1.0（方案阶段）
日期：2026-12-21
依据：`docs/中国电信SMGP协议 V3.0.pdf`

> 本阶段只输出方案与 UI 设计（见 `docs/SMGP测试工具UI设计.md`），代码尚未生成。
> 目标目录 `smgp/` 预留给后续实现。

---

## 1. 目标与定位

做一个**单文件、绿色、体积小巧**的 SMGP V3.0 协议调试/测试工具，用于：

1. 作为 **客户端（ESME/SP）** 连接真实或模拟的 SMGW，登录、提交短信、查询、链路检测、退出。
2. 作为 **服务端（SMGW）** 监听端口，接收客户端连接，按规则应答，并主动下发（Deliver）短信/状态报告。
3. 通过**自定义 Mock 规则**模拟各种正常/异常响应，用于联调与容错测试（鉴权失败、非法字段、延迟、丢包、乱序、主动下发等）。
4. 以**十六进制 + 结构化字段**双视图展示每一个收发报文，便于定位协议问题。

技术约束（用户指定）：

- C/C++ + 原生 Win32 SDK（Win32 API / common controls），**不使用 MFC / WTL / Qt / duilib 等任何第三方 UI 库**。
- 只依赖系统自带 DLL（`user32`、`kernel32`、`gdi32`、`comctl32`、`comdlg32`、`advapi32`、`ws2_32`、`crypt32`）。
- 以**编译后体积较小**为目标：`-Os` / `/O1`，函数级裁节，动态 CRT，禁用异常与 RTTI，避免 C++ STL 重模板。

---

## 2. 协议要点（来自规范，作为实现依据）

### 2.1 网络与连接

| 项目 | 规范值 |
| --- | --- |
| 传输层 | TCP，客户/服务器模式 |
| 连接方式 | 长连接、短连接两种；长连接需链路检测保活 |
| 常用端口 | SP↔SMGW `8890`；SMGW↔SMGW `8900`；SMGW↔GNS `8901`；预付费 `9100` |
| 保活参数 | C=3 分钟（空闲发送间隔），T=60 秒（响应超时），N=3（重试次数） |
| 消息重发 | R=60 秒，N=3；等待响应 T=60 秒，N=3 |
| 滑动窗口 | W=16（应答前未确认消息不超过 16 条） |
| 整数字节序 | 按 SMPP 惯例为**网络字节序（大端）**；规范未显式声明，工具做成可切换选项，默认大端 |

### 2.2 消息结构

```
Message = Message Header (12 字节，所有消息公共) + Message Body
```

消息头（6.1 / 5.2.1）：

| 字段 | 长度 | 类型 | 说明 |
| --- | --- | --- | --- |
| PacketLength | 4 | Integer | 包头 + 包体总字节数 |
| RequestID | 4 | Integer | 请求标识，请求/响应一一对应 |
| SequenceID | 4 | Integer | 流水号，请求方分配，0..0xFFFFFFFF 循环累加，响应必须回填相同值 |

消息体：必选参数（定长字段）+ 可选参数（TLV）。

TLV（5.1.2）：`Tag(2) + Length(2) + Value(变长)`。

Octet String：定长，不足时左对齐、右侧补 `0x00`（除非字段另有说明）。

### 2.3 命令字（RequestID，6.1.2）

| 请求 | ID | 响应 | ID |
| --- | --- | --- | --- |
| Login | 0x00000001 | Login_Resp | 0x80000001 |
| Submit | 0x00000002 | Submit_Resp | 0x80000002 |
| Deliver | 0x00000003 | Deliver_Resp | 0x80000003 |
| Active_Test | 0x00000004 | Active_Test_Resp | 0x80000004 |
| Forward | 0x00000005 | Forward_Resp | 0x80000005 |
| Exit | 0x00000006 | Exit_Resp | 0x80000006 |
| Query | 0x00000007 | Query_Resp | 0x80000007 |
| Query_TE_Route | 0x00000008 | 对应 Resp | 0x80000008 |
| Query_SP_Route | 0x00000009 | 对应 Resp | 0x80000009 |
| Payment_Request | 0x0000000A | 对应 Resp | 0x8000000A |
| Payment_Affirm | 0x0000000B | 对应 Resp | 0x8000000B |
| Query_UserState | 0x0000000C | 对应 Resp | 0x8000000C |
| Get_All_TE_Route | 0x0000000D | 对应 Resp | 0x8000000D |
| Get_All_SP_Route | 0x0000000E | 对应 Resp | 0x8000000E |
| Update_TE_Route | 0x0000000F | 对应 Resp | 0x8000000F |
| Update_SP_Route | 0x00000010 | 对应 Resp | 0x80000010 |
| Push_Update_TE_Route | 0x00000011 | 对应 Resp | 0x80000011 |
| Push_Update_SP_Route | 0x00000012 | 对应 Resp | 0x80000012 |

工具优先完整实现：`Login / Submit / Deliver / Active_Test / Exit / Query` 及其响应；其余命令以**通用报文编辑器（原始字节 + 结构化字段）**覆盖，保证任何命令均可构造与解析。

### 2.4 关键消息体（必选字段摘要）

**Login**（5.2.2.1.1）：ClientID[8]、AuthenticatorClient[16]、LoginMode[1]（0 发送/1 接收/2 收发）、TimeStamp[4]、ClientVersion[1]。

**Login_Resp**（5.2.2.1.2）：Status[4]、AuthenticatorServer[16]、ServerVersion[1]（可选）。

**Submit**（5.2.2.2.1）：MsgType[1]、NeedReport[1]、Priority[1]、ServiceID[10]、FeeType[2]、FeeCode[6]、FixedFee[6]、MsgFormat[1]、ValidTime[17]、AtTime[17]、SrcTermID[21]、ChargeTermID[21]、DestTermIDCount[1]、DestTermID[21×N]、MsgLength[1]、MsgContent[MsgLength]、Reserve[8]；可选 TLV：TP_pid、TP_udhi、LinkID、ChargeUserType、ChargeTermType、ChargeTermPseudo、DestTermType、DestTermPseudo、PkTotal、PkNumber、SubmitMsgType、SPDealResult、MServiceID。

**Submit_Resp / Deliver_Resp**（5.2.2.2.2 / 5.2.2.3.2）：MsgID[10]、Status[4]。

**Deliver**（5.2.2.3.1）：MsgID[10]、IsReport[1]、MsgFormat[1]、RecvTime[14]、SrcTermID[21]、DestTermID[21]、MsgLength[1]、MsgContent[MsgLength]、Reserve[8]；可选 TLV：TP_pid、TP_udhi、LinkID、SrcTermType、SrcTermPseudo、SubmitMsgType、SPDealResult。

**Active_Test / Active_Test_Resp / Exit / Exit_Resp**：无消息体，仅 12 字节头。

**Query / Query_Resp**（5.2.2.7）：QueryTime[8]、QueryType[1]、QueryCode[10]；响应含 MT_TLMsg、MT_Tlusr、MT_Scs、MT_WT、MT_FL、MO_Scs、MO_WT、MO_FL、Reverse[8]。

### 2.5 鉴权算法（6.2.2 / 6.2.7）

```
Timestamp 字符串  = MMDDHHMMSS（10 位 ASCII，左补 '0'）
AuthenticatorClient = MD5(ClientID + 0x00*7 + SharedSecret + Timestamp字符串)
AuthenticatorServer = MD5(Status(4字节网络序) + AuthenticatorClient + SharedSecret)
```

- SharedSecret 最长 15 字节，双方预共享。
- MD5 使用系统 CryptoAPI（`crypt32`/`advapi32`），不引入第三方加密库。

### 2.6 Status 码与错误码

- Status（6.2.6）：0 成功；1 系统忙；2 超过最大连接数；10 消息结构错；11 命令字错；12 序列号重复；20 IP 地址错；21 认证错；22 版本太高；30–49 各类字段非法；50–55 其它用途；128–255 厂家自定义。工具内置中文释义表。
- 状态报告（6.2.63，SMPP 3.4 格式）：`id:... sub:... dlvrd:... submit date:... done date:... stat:... err:... text:...`，`stat` 取 `DELIVRD/EXPIRED/DELETED/UNDELIV/ACCEPTD/UNKNOWN/REJECTD`，`err` 取 `000..010/999`。工具提供状态报告文本生成器与解析器。

### 2.7 TLV 标签（6.3.1）

0x0001 TP_pid、0x0002 TP_udhi、0x0003 LinkID、0x0004 ChargeUserType、0x0005 ChargeTermType、0x0006 ChargeTermPseudo、0x0007 DestTermType、0x0008 DestTermPseudo、0x0009 PkTotal、0x000A PkNumber、0x000B SubmitMsgType、0x000C SPDealResult(SPDealReslt)、0x000D SrcTermType、0x000E SrcTermPseudo、0x000F NodesCount、0x0010 MsgSrc、0x0011 SrcType、0x0012 MServiceID。

---

## 3. 总体架构

```
┌──────────────────────────────────────────────────────────────────┐
│                        UI 层 (Win32 SDK)                          │
│  主窗口 / 菜单 / 工具栏 / 状态栏 / Tab 页 / 对话框 / 自绘报文列表    │
└───────────────┬──────────────────────────────┬───────────────────┘
                │ 窗口消息 (WM_APP_*)          │ 用户操作
┌───────────────▼───────────────┐  ┌───────────▼───────────────────┐
│      控制层 (App Controller)   │  │   报文构造/解析视图模型         │
│  模式切换、会话状态机、调度     │  │  字段表驱动 → 结构体 ↔ 界面      │
└───────┬───────────────────────┘  └───────────┬───────────────────┘
        │                                      │
┌───────▼────────────────┐  ┌───────────────────▼──┐  ┌────────────────┐
│ 网络层 (Winsock2)       │  │ 协议层 (Codec)        │  │ Mock 引擎       │
│ WSAAsyncSelect 事件驱动 │  │ 表驱动字段描述        │  │ 规则匹配 + 动作  │
│ 客户端 connect/服务端   │  │ 头/体编解码、TLV      │  │ 应答/下发/异常   │
│ listen/accept           │  │ MD5、校验、状态报告   │  │ 规则持久化(INI) │
└───────┬────────────────┘  └───────────────────────┘  └────────────────┘
        │
┌───────▼────────────────┐
│ 工具层：十六进制、缓冲区 │
│ 日志落盘、INI 配置       │
└────────────────────────┘
```

设计取舍：

- **网络模型**：采用 `WSAAsyncSelect` 把 socket 事件投递到窗口消息循环，**与 UI 共用单线程消息泵**，避免多线程同步复杂度，代码量与体积都小；仅在 `connect()`/`listen()` 这类可能阻塞的调用上做异步处理（非阻塞 socket + `WSAAsyncSelect(FD_CONNECT/FD_ACCEPT)`）。
- **并发连接**：服务端可同时接纳多个客户端，用 socket 句柄作为 key 管理会话表（数组 + 线性查找，测试场景连接数少，足够）。
- **表驱动编解码**：每种消息用一张字段描述表定义（字段名、长度固定/动态、类型、枚举释义、所属 TLV），编码/解码/界面字段生成共用该表。新增命令主要改表，不改逻辑，代码体积小、可扩展性高。
- **不引入线程**：保活、超时、延迟应答用 `SetTimer` + `WM_TIMER` 驱动，天然线程安全。
- **鉴权**：CryptoAPI 计算 MD5；允许在 UI 中关闭鉴权校验（方便构造异常包）。

---

## 4. 功能模块

### 4.1 客户端模式

1. 配置远端 IP/端口（默认 `127.0.0.1:8890`）、ClientID、SharedSecret、LoginMode、ClientVersion。
2. `连接` → TCP connect → 自动发送 Login（或手动发送，便于测试）。
3. 收发各命令报文；Submit 支持多接收号码（DestTermIDCount）；支持从 UI 编辑任意字段与 TLV。
4. 收到 `*_Resp` 按 SequenceID 与请求配对显示；支持 Active_Test 自动保活与超时/重发计数。
5. `退出` 发送 Exit 并关闭连接（短连接模式每次操作后自动关闭）。

### 4.2 服务端模式

1. 配置监听 IP/端口、是否校验鉴权、SharedSecret、ServerVersion、默认应答 Status。
2. `开始监听` → accept 客户端 → 等待 Login → 按 Mock 规则返回 Login_Resp。
3. 对 Submit/Deliver/Query/Active_Test/Exit 按规则应答。
4. 支持**主动下发**：按规则或手动触发 Deliver（文本短信 / 状态报告），测试客户端接收链路。
5. 多客户端会话列表，可查看/强制断开任一会话。

### 4.3 自定义 Mock 引擎（核心特色）

规则为有序列表，自顶向下匹配，命中即执行；可单独启用/禁用、上下调整优先级。

**匹配条件（可组合，AND 关系）**

- RequestID（支持命令名或十六进制，支持通配符 `*`）
- SequenceID 范围 / 模式（如“每 N 条命中一次”）
- 字段条件：字段名 + 运算符（`==`、`!=`、`contains`、`hex==`）+ 期望值（文本/十六进制）
- 来源会话（服务端多客户端时按 ClientID/地址过滤）

**动作（可组合）**

- `应答`：按模板构造响应包（字段可编辑，支持占位符，如 `{seq}` 回填请求 SequenceID、`{msgid}`、`{status}`、`{now}`）
- `忽盆/丢包`：不回包
- `延迟`：延时 N 毫秒后执行（用于超时测试）
- `篡改`：在应答前修改指定字段（如错误 Status、错误长度、非法 TLV）
- `主动下发`：发送 Deliver（文本或状态报告）
- `断链`：关闭 TCP 连接
- `记录统计`：命中次数计数，UI 展示

**持久化**：`smgp_mock.ini`（Windows 私有 profile API `WritePrivateProfileString`，原生、零依赖），支持导入/导出规则文件。

**内置模板**（开箱即用）：登录成功/鉴权失败(Status=21)/版本过高(22)/系统忙(1)/Submit 成功/Submit 非法 MsgType(30)/ActiveTest 正常/延迟 5 秒应答/主动下发文本短信/主动下发状态报告。

### 4.4 报文监视与日志

- 报文列表列：序号、时间、方向（收/发）、会话、RequestID（名称 + 十六进制）、SequenceID、长度、Status、摘要（号码/内容片段）。
- 双击报文打开详情：左侧十六进制 + ASCII 转储，右侧按字段表解析的结构化树（可展开 TLV）。
- 原始字节编辑模式：可直接粘贴/修改十六进制字节串发送（构造畸形包）。
- 日志分级：信息/警告/错误/收发报文；支持过滤、清空、保存为文本文件。
- 校验开关：PacketLength 自动重算 / 手动固定；字节序大端/小端切换；Octet String 补位方式切换。

---

## 5. 目录结构与构建

```
smgp/                         # 代码根目录（本阶段为空，后续生成）
├─ src/
│  ├─ main.c                  # 入口、消息循环
│  ├─ ui/
│  │  ├─ ui_main.c/.h         # 主窗口、菜单、工具栏、状态栏、Tab
│  │  ├─ ui_connect.c/.h      # 连接/会话页
│  │  ├─ ui_compose.c/.h      # 报文构造页
│  │  ├─ ui_traffic.c/.h      # 报文监视页 + 详情
│  │  ├─ ui_mock.c/.h         # Mock 规则页 + 规则编辑对话框
│  │  └─ ui_common.c/.h       # 控件辅助、自绘、字体
│  ├─ core/
│  │  ├─ smgp_defs.h          # 命令字、Status、TLV、枚举
│  │  ├─ smgp_msg.h/.c        # 消息字段描述表（表驱动核心）
│  │  ├─ smgp_codec.h/.c      # 编解码、长度计算、校验
│  │  ├─ smgp_auth.h/.c       # MD5 鉴权、状态报告生成/解析
│  ├─ net/
│  │  └─ net_session.h/.c     # Winsock2、连接/监听、收发缓冲、事件
│  ├─ mock/
│  │  └─ mock_engine.h/.c     # 规则匹配、动作执行、INI 持久化
│  └─ util/
│     ├─ util_hex.h/.c        # 十六进制转换、dump
│     ├─ util_buf.h/.c        # 动态缓冲
│     └─ util_log.h/.c        # 日志
├─ res/
│  ├─ app.rc                  # 资源脚本（菜单、对话框、图标、版本）
│  └─ resource.h
├─ build/
│  ├─ Makefile                # MinGW-w64
│  ├─ build_mingw.bat
│  └─ build_msvc.bat          # MSVC cl.exe
└─ README.md                  # 编译与使用方法（实现阶段输出）

docs/                         # 方案与设计（本阶段输出）
├─ 中国电信SMGP协议 V3.0.pdf
├─ SMGP测试工具方案设计.md
└─ SMGP测试工具UI设计.md
```

构建与体积控制：

- 工具链：MinGW-w64（`gcc -Os -s -ffunction-sections -fdata-sections -Wl,--gc-sections`）或 MSVC（`cl /O1 /GL` + `link /OPT:REF /OPT:ICF`）。
- 以 C 为主、少量 C++（如需）， disable exceptions/RTTI；不链接 `libstdc++` 重模板。
- 动态链接系统 CRT 与系统 DLL，最终单个 EXE，预期 < 300 KB。
- 图标/位图使用系统 stock icon 或极小自绘资源，避免大资源文件。

---

## 6. 开发阶段（实现时按此推进）

| 阶段 | 内容 | 产出 |
| --- | --- | --- |
| P0 | Win32 主窗口骨架、Tab、菜单、资源脚本、构建脚本 | 可编译运行的空壳 |
| P1 | 协议层：字段表驱动、头/体编解码、TLV、MD5、状态报告 | 单元自测（自环编解码一致） |
| P2 | 网络层：WSAAsyncSelect 客户端/服务端、会话管理、收发缓冲 | 可连接、可收发原始报文 |
| P3 | UI：连接页、构造页、监视页、报文详情 | 完整手工收发流程 |
| P4 | Mock 引擎 + 规则页 + 内置模板 + INI 持久化 | 可自定义应答/下发/异常 |
| P5 | 日志、配置持久化、鉴权开关、字节序/长度校验选项 | 可用版本 |
| P6 | 自测：客户端↔服务端自环、异常包、状态报告 | 验收 |

验收标准：同一进程内“客户端连接自身服务端”，完成 Login→Submit→Submit_Resp→主动 Deliver→Active_Test→Exit 全流程，报文监视能正确解析每个字段；Mock 规则能稳定复现鉴权失败、延迟、篡改场景。

---

## 7. 风险与假设

1. **整数字节序**：规范未显式声明，按 SMPP 惯例默认大端；UI 提供切换，联调时以真实网关为准。
2. **字段长度边界**：`MsgContent` 长度由 `MsgLength`（1 字节，最大 255）决定；超长文本需 split，本工具首版不做自动拆分为多条，仅提示。
3. **长连接滑动窗口 W=16**：首版实现“顺序发送 + 响应配对展示”，并发窗口流控作为可选增强，不影响基本测试。
4. **扩展计费/电子商务接口**（规范第 2、3 部分，本文不含）：Payment_* 等命令仅提供通用字节编辑支持，不做字段级语义解析。
