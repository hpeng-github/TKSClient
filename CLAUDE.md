# TKS 项目编码规范

> 本文件为项目强制规范，IDE 自动加载到每次对话上下文。所有代码（含 AI 生成）必须严格遵守。

---

## 1. 项目架构概览

### 目录结构

```
TKS/
├── librarys/                      # 底层库
│   ├── Common/                    # 通用工具 + 网络 + 行情元数据
│   │   ├── utils/
│   │   │   ├── Func/              # CTypes.h, CMathex.h, commonDef.h, STLHelper.h, strings.h ...
│   │   │   ├── Concurrency/       # CThreadPool, CExecutorHub, CStrand
│   │   │   ├── Serialize/         # ByteBuffer, SchemaContext
│   │   │   ├── Log/               # CLogCenter (spdlog 封装)
│   │   │   ├── Template/          # CAutoSingletonT, CManualSingletonT
│   │   │   ├── Algorithm/         # SortAlgorithm (二分查找)
│   │   │   └── Auxiliary/         # IncSumContainer (增量求和)
│   │   ├── quoter/                # QuoteMeta.h, SecurityCategory.h, QuoteFunc.h
│   │   ├── net/                   # 通用网络工厂
│   │   └── net_xt/                # Xt 协议网络层
│   └── UiBase/                    # Qt UI 组件库
│       ├── QWidget/
│       │   ├── BaseWidget/        # CWidget, CWidgetList, CPushButton, CLineEdit, CComboBox ...
│       │   ├── BaseTable/         # CHpfTable, CHpfTableModel, IBaseTableDelegate, DualValue
│       │   ├── CustomWidget/      # CFilterTabBar, CCustomWindow, CSplitContainer ...
│       │   ├── DockWidget/        # IDockableWidget, CDockManager, CDockSplitter
│       │   ├── KLineWidget/       # CKLineMainWidget, CKLineGraphWidget, CKLinePainter
│       │   ├── BaseDialog/        # IBaseDialog, CCustomDialog
│       │   └── SoftKeyboard/      # CSoftKeyboardWidget
│       ├── UiResource/            # CThemeManager, CColorCenter, CImageCenter, CStyleSheetCenter
│       ├── UiEvent/               # CEventDeliverer 事件分发
│       └── utils_ui/              # UI 工具函数
├── src/                           # 应用层
│   ├── Client/
│   │   ├── ClientManager/         # CClientManager, CDataInitializer, QuoteSourceTypes
│   │   └── XtQuoteClient/         # CXtQuoteClient, CMirrorDecoder, XtDataDecoder
│   ├── Env/                       # CUserSettings 用户配置
│   ├── Ui/
│   │   ├── UiMain/                # CMainWindow, CMainTitleBar, CMainNavView
│   │   ├── BasePanel/             # IBasePanelManager 面板基类
│   │   ├── Quote/QuotePanel/      # CQuotePanelManager, CQuoteStockListPanel, CQuoteChartPanel
│   │   ├── Home/HomePanel/        # 主页面板
│   │   ├── Trade/TradePanel/      # 交易面板
│   │   ├── Strategy/StrategyPanel/# 策略面板
│   │   ├── Tools/ToolsPanel/      # 工具面板
│   │   ├── Setting/SettingPanel/  # 设置面板
│   │   ├── Profile/ProfilePanel/  # 个人中心
│   │   └── StatusBar/             # 状态栏
│   └── UiComponent/
│       └── LoginDialog/           # 登录对话框
├── protocol/                      # 数据协议
│   ├── IData/                     # IData 抽象接口
│   └── Quote/                     # Quote 结构体 (部分代码生成)
├── bufferix/                      # 数据中心
│   ├── CInstrumentCenter          # 合约注册中心
│   ├── CQuotePriceCenter          # 行情价格中心
│   ├── CWatchlistManager          # 自选股管理
│   └── CMarketStatsCollector      # 市场统计
├── external/                      # 第三方依赖
│   └── include/                   # fmt, jsoncons, spdlog, QtAwesome
├── TradeKScopeClient/             # 程序入口
│   ├── main.cpp                   # 入口
│   ├── CBootstrap.cpp             # 启动引导
│   └── Resource/                  # QSS 样式、SVG 图标、QRC 资源
└── scripts/                       # Python 代码生成器
```

### 依赖关系

```
TradeKScopeClient → src → librarys(Common + UiBase) → external
                              ↓
                          protocol + bufferix
```

### 模块职责

- **`librarys/Common/utils/`** — 类型别名、数学函数、线程池、序列化、日志、单例模板
- **`librarys/Common/quoter/`** — 证券分类、市场定义、行情元数据
- **`librarys/Common/net_xt/`** — Xt 协议网络层
- **`librarys/UiBase/QWidget/BaseWidget/`** — CWidget、CWidgetList、CPushButton 等基础控件
- **`librarys/UiBase/QWidget/BaseTable/`** — CHpfTable 高性能表格框架
- **`librarys/UiBase/QWidget/CustomWidget/`** — CFilterTabBar、CCustomWindow 等复合控件
- **`librarys/UiBase/QWidget/DockWidget/`** — IDockableWidget 停靠面板系统
- **`librarys/UiBase/QWidget/KLineWidget/`** — CKLineMainWidget K线图表
- **`librarys/UiBase/UiResource/`** — CThemeManager 主题、CImageCenter 图标、CColorCenter 颜色
- **`src/Ui/Quote/QuotePanel/`** — 行情面板：合约列表、K线详情、盘口
- **`src/Client/XtQuoteClient/`** — Xt 行情客户端、镜像解码器
- **`src/Env/`** — 用户设置、路径管理

---

## 2. 强制编码规范

### 2.1 禁止项

- **【强制】禁止 `auto`**：所有变量必须显式写出完整类型名
- **【强制】禁止基本类型**：必须使用 `CTypes.h` 中的别名
  - `int` → `r_int32`，`unsigned int` → `r_uint32`
  - `short` → `r_int16`，`unsigned short` → `r_uint16`
  - `long long` → `r_int64`，`unsigned long long` → `r_uint64`
  - `unsigned char` → `r_uint8`，`char` 保留（字符串用）
  - 例外：`size_t` 保留、`unsigned long` 保留（Windows API 要求）
- **【强制】禁止浮点直接比较**：必须使用 `CMathex.h` 中的函数
  - `a == b` → `tku::isEqual(a, b)`
  - `a > b` → `tku::isGreater(a, b)`
  - `a < b` → `tku::isLess(a, b)`
  - `a == 0` → `tku::isZero(a)`
  - `a > 0` → `tku::isGreaterThanZero(a)`
  - 例外：整数类型直接用 `>` `<` `==`
- **【强制】禁止魔法数字**：`0/1/2` 等离散值必须用枚举或常量替代
  - 禁止：`if (nIndex == 0) ... else if (nIndex == 1) ...`
  - 禁止：`if (nType == 0 || nType == 1 || nType == 2)`
  - 正确：`switch (eType) { case MARKET_DROPDOWN_STOCK: ... }`
  - 正确：`static const int s_tabIDs[] = { ... };` + 遍历
- **【强制】禁止硬编码字符串常量**：市场代码等必须用 `QuoteMeta.h` 中的常量
  - 禁止：`if (strMarket == "SH")`
  - 正确：`if (isStockMarket(strMarket))` 或 `if (strMarket == MARKET_SHANGHAI)`
- **【强制】模板闭合尖括号必须加空格**：嵌套模板的 `>>` 必须写为 `> >`
  - 禁止：`std::vector<std::vector<r_int32>>`
  - 正确：`std::vector<std::vector<r_int32> >`
  - 禁止：`QMap<r_int32, QPair<QString, r_int32>>`
  - 正确：`QMap<r_int32, QPair<QString, r_int32> >`
- **【强制】Qt signal/slot 的 SIGNAL/SLOT 宏中必须使用原始类型名**：Qt MOC 按类型名字符串匹配，不识别 typedef 别名
  - 禁止：`connect(this, SIGNAL(valueChanged(r_int32)), ...)`
  - 正确：`connect(this, SIGNAL(valueChanged(int)), ...)`
  - 例外：自定义 signal/slot 可用 `r_int32`（MOC 会按声明生成对应签名）

### 2.2 变量命名前缀（按类型）

| 类型 | 前缀 | 示例 |
|---|---|---|
| `QString` | `qs` | `qsUserName` |
| `std::string` | `str` | `strUserName` |
| 整型 (`r_int32`/`r_uint32` 等) | `n` | `nCount` |
| 布尔型 | `b` | `bEnabled` |
| 浮点型 | `f` | `fPrice` |
| 裸指针 `T*` | `p` | `pWidget` |
| `std::shared_ptr`/`unique_ptr` | `ptr` | `ptrManager` |
| Qt 智能指针 `QPointer` 等 | `qptr` | `qptrLabel` |

### 2.3 命名规则

| 类型 | 规则 | 示例 |
|---|---|---|
| 类/结构体 | `C` 前缀 + PascalCase | `CQuotePanel`、`StockSnap` |
| 函数 | camelCase | `setMarketFilter()` |
| 成员变量 | `m_` + 类型前缀 + camelCase | `m_pSnapshotWidget`、`m_nCount` |
| 局部变量 | 类型前缀 + camelCase | `nMarketIndex`、`bHasStock` |
| 枚举类型 | `E` 前缀 + PascalCase | `EMarketDropdown` |
| 枚举值 | 全大写下划线 | `MARKET_DROPDOWN_STOCK` |
| 常量/宏 | 全大写下划线 | `TABLE_DEFAULT_ROW_HEIGHT` |
| 命名空间 | 小写 | `tkc`、`tkb`、`tkq`、`tksc` |

### 2.3.1 QML vs C++ 控件命名约定

| 后缀 | 含义 | 基类 | 说明 |
|---|---|---|---|
| `Widget` | C++ QWidget 控件 | `CWidget` / `CEventWidgetT<Qxxx>` | 使用 QPainter 自绘，适合高频数据刷新、精确像素控制 |
| `View` | QML 宿主控件 | `CQmlWidget` | 使用 QML 声明式渲染，适合动画、卡片、流式内容 |
| `Page` | 页面级容器 | `CWidget` | 不论底层是 C++ 还是 QML，页面级容器统一用 Page |
| `Dialog` | 弹窗 | `IBaseDialog` / `CCustomDialog` | 不论底层是 C++ 还是 QML，弹窗统一用 Dialog |
| `Manager` | 管理逻辑类 | 非 widget | 不渲染 UI，只管理面板生命周期和数据路由 |

**规则：**
- 改造现有 C++ Widget 为 QML 时，类名从 `XxxWidget` 改为 `XxxView`，继承改为 `CQmlWidget`
- QML 文件放在控件同级目录的 `qml/` 子目录下
- QML 中通过 `theme.color("CLR_xxx")` 绑定主题颜色，禁止硬编码颜色值
- View 类通过 `QMetaObject::invokeMethod` 调用 QML 端函数，QML 端通过 context property 调用 C++

### 2.4 成员变量格式规范

- **【强制】结构体成员变量与类成员变量统一加 `m_` 前缀**（如 `m_nFieldID`、`m_pFields`），结构体不加 `m_` 仅限纯 C POD 结构
- **【强制】命名中 `Id` 结尾一律用 `ID`**（大写 D），如 `m_nFieldID`、`m_nClassID`，不写 `m_nFieldId`
- **【强制】重要字段（如 ID 类）排在成员最前面，与其他成员之间空一行**
- **【强制】成员变量按类型复杂度排序**：简单类型（标量、指针）在前，复杂类型（vector、map、智能指针）在后；同类内按字节大小从小到大
- **【强制】成员变量声明处禁止直接 `= 初始值`**（如 `m_nCount = 0`），必须在构造函数中初始化
- **【强制】构造函数初始化列表格式**：每个成员单独一行，`{}` 分两行且中间空行，结构体和类统一。示例：
  ```
  Constructor()
      : m_nA(0)
      , m_nB(0)
  {
      
  }
  ```
- **【强制】同一头文件中成员变量类型与名称之间用空格对齐（tab = 4 个空格）**：最短类型至少 6 个 tab（24 空格）间距，最长类型适当缩减，保证同一结构体/类内名称列对齐

### 2.5 组件复用

- **Qt 控件**：优先复用 `librarys/UiBase/QWidget/` 中的封装组件，禁止直接使用原生 Qt 控件（除非 UiBase 无对应封装）
- **通用函数**：优先在 `librarys/Common/utils/` 中查找复用；新增通用函数必须放入 utils 模块
- **证券/市场定义**：使用 `librarys/Common/quoter/` 中的常量和函数，禁止重新定义

### 2.6 预编译头文件规范

- **【强制】全局只有三个 PCH 头文件**，禁止自行创建 stdafx.h：
  - `librarys/Common/stdafx_3rd.h` — 底层库通用（boost + std + CTypes.h + boost.Asio）
  - `librarys/UiBase/stdafx_ui.h` — UI 层（`#include "stdafx_3rd.h"` + Qt + utils/Func）
  - `src/stdafx.h` — 应用层（`#include "stdafx_ui.h"` + fmt + src 特有头）
- **【强制】包含关系**：`stdafx.h` → `stdafx_ui.h` → `stdafx_3rd.h`，逐层引用，禁止重复包含
- **【强制】stdafx.cpp 只能 include 三者之一**：
  - 底层库项目（utils, quoter, net, net_xt, bufferix, protocol）→ `#include "stdafx_3rd.h"`
  - UI 项目（UiBase 子项目, src/Ui 子项目, TradeKScopeClient）→ `#include "stdafx_ui.h"`
  - 应用层非 UI 项目（XtQuoteClient, ClientManager, Env）→ `#include "stdafx.h"`
- **【强制】vcxproj 的 `<PrecompiledHeaderFile>` 和 `<ForcedIncludeFiles>` 必须与上述对应**

---

## 3. utils 模块复用清单

路径：`librarys/Common/utils/`

### Func/ — 核心工具

| 头文件 | 用途 | 关键 API |
|---|---|---|
| `CTypes.h` | 类型别名 | `r_int32`、`r_uint64`、`r_int64` 等 |
| `CMathex.h` | 浮点比较、非法值 | `isEqual()`、`isZero()`、`isGreater()`、`IllegalDouble` |
| `commonDef.h` | 锁类型、格式标志 | `RWMutex`、`WriteLock`、`ReadLock`、`Mutex`、`Lock`、`EFormatFlag` |
| `commonFunc.h` | 通用函数 | `invalidValue<T>()`、`safeDeletePtr()`、`safeClearContainer()` |
| `STLHelper.h` | 容器辅助 | `find()`、`contain()`、`remove()` |
| `strings.h` | 字符串工具 | `hash_fnv1a()`、`""_hash` 字面量、`to_decimal_string()` |
| `CFlags.h` | 位标志 | `CFlags<Enum>`、`TK_DECLARE_FLAGS` 宏 |
| `CTimeTool.h` | 时间工具 | `curtime()`、`clock()`、`clockMSec()` |
| `commonID.h` | 模块 ID | `G_ID_QUOTE`、`G_ID_TRADE`、`G_ID_HOME` 等 |

### Concurrency/ — 线程

| 头文件 | 用途 |
|---|---|
| `CThreadPool.h` | 通用线程池，`submit()` 返回 `std::future` |
| `CExecutorHub.h` | 单例线程池管理器，按 `EThreadPoolType` 分池 |
| `CStrand.h` | 串行执行器，同 strand 有序、跨 strand 并发 |

### 其他

| 头文件 | 用途 |
|---|---|
| `Serialize/ByteBuffer.h` | 二进制读写缓冲区 |
| `Serialize/SchemaContext.h` | 协议字段元数据、版本映射 |
| `Log/CLogCenter.h` | spdlog 封装，`LOGI`/`LOGW`/`LOGE` 宏 |
| `Template/CAutoSingletonT.h` | 自动初始化单例 |
| `Template/CManualSingletonT.h` | 手动初始化单例 |
| `Algorithm/SortAlgorithm.hpp` | 二分查找 |
| `Auxiliary/IncSumContainer.h` | 增量求和容器 |

---

## 4. UiBase 模块复用清单

路径：`librarys/UiBase/QWidget/`

### BaseWidget/ — 基础控件

| 类 | 用途 |
|---|---|
| `CWidget` | 基础 widget（事件路由 + 主题） |
| `CWidgetList` | 线性容器（H/V，stretch/固定项） |
| `CPushButton` | 多状态按钮（图片网格） |
| `CIconButton` | 图标按钮 |
| `CToolButton` | 工具按钮（SVG 支持） |
| `CCheckBox` | 复选框 |
| `CComboBox` | 下拉框（可编辑、弹出方向） |
| `CLineEdit` | 输入框（类型化 get/set） |
| `CLabel` | 标签（省略模式） |
| `CStackedWidget` | 页面切换容器 |
| `CScrollBar` | 滚动条 |
| `CFrame` | 帧（主题背景） |

### BaseTable/ — 高性能表格

| 类 | 用途 |
|---|---|
| `CHpfTable` | 表格主控件（列宽管理、刷新控制） |
| `CHpfTableModel` | 数据模型（排序、行/列数） |
| `IBaseTableDelegate` | 单元格绘制委托 |
| `DualValue<T>` | 双缓冲值（实时/显示） |
| `CFlashDelegate` | 价格变动闪烁 |

### CustomWidget/ — 复合控件

| 类 | 用途 |
|---|---|
| `CFilterTabBar` | 筛选标签栏（单选 + 下拉多选 + 分层 ID） |
| `CCustomWindow` | 自定义窗口（标题栏 + 系统按钮） |
| `CSplitContainer` | 分割容器（可拖拽） |
| `CGeneralTabControl` | 通用标签页控件 |
| `CPushButtonGroup` | 互斥按钮组 |
| `CImageWidget` | 九宫格图片控件 |

### DockWidget/ — 停靠系统

| 类 | 用途 |
|---|---|
| `IDockableWidget` | 可停靠面板基类 |
| `CDockManager` | 停靠管理器 |
| `CDockSplitter` | 停靠分割器 |

### KLineWidget/ — K线图表

| 类 | 用途 |
|---|---|
| `CKLineMainWidget` | K线主视图 |
| `CKLineGraphWidget` | 图表绘制区 |
| `CKLinePainter` | 静态绘制器 |
| `CKLineDataModel` | 数据模型 |

### UiResource/ — 主题资源

| 类 | 用途 |
|---|---|
| `CThemeManager` | 主题总控（颜色/字体/样式） |
| `CColorCenter` | 颜色中心（涨跌色方案） |
| `CImageCenter` | 图标中心（SVG 加载） |
| `CStyleSheetCenter` | QSS 样式中心 |
| `CThemeDef` | CLR_xxx 枚举、主题指标 |

---

## 5. 市场与证券定义

路径：`librarys/Common/quoter/`

### 市场常量（QuoteMeta.h）

| 常量 | 值 | 说明 |
|---|---|---|
| `MARKET_SHANGHAI` | "SH" | 上交所 |
| `MARKET_SHENZHEN` | "SZ" | 深交所 |
| `MARKET_CFFEX` | "IF" | 中金所 |
| `MARKET_SHFE` | "SF" | 上期所 |
| `MARKET_DCE` | "DF" | 大商所 |
| `MARKET_CZCE` | "ZF" | 郑商所 |
| `MARKET_INE` | "INE" | 能源中心 |
| `MARKET_GFEX` | "GF" | 广期所 |

### 市场判断函数（QuoteMeta.h）

| 函数 | 判断 |
|---|---|
| `isStockMarket(str)` | SH / SZ |
| `isFutureMarket(str)` | IF / SF / DF / ZF / INE / GF |
| `isOptionMarket(str)` | IFO / SFO / DFO / SHO / SZO |
| `isStockOptionMarket(str)` | SHO / SZO |

### 证券分类（SecurityCategory.h）

#### 当前布局（64 位 TKSecuClass，待重构）

```
63  62  61  58  57  52  51  44  43  40  39  32  31  30  29           0
┌─────┬───────┬─────────┬─────────┬─────────┬─────────┬─────┬──────────────┐
│unused│ Board │MajorKind│MinorKind│DetailKind│ Market  │unused│  Attribute   │
│ 2bit │ 4bit  │  6bit   │  8bit   │  4bit   │  8bit   │ 2bit│   30bit      │
└─────┴───────┴─────────┴─────────┴─────────┴─────────┴─────┴──────────────┘
```

**问题**：
- Board（4bit）是股票专属概念（主板/创业板/科创板），对期货/基金无意义但独占字段
- MinorKind（8bit）期货段存交易所，与 Market（8bit）重复
- 层级不严格树形：Board 和 MajorKind 对股票重叠，Market 不在最高位
- DetailKind（4bit，max 16）不够存期货品种（~93 个）
- 字段顺序不符合层级关系（Board 在 Market 前面，但逻辑上 Market 应排第一）

#### 重构目标：严格树形层级，按高位到低位依次排列

预留 2 位（p4delta 压缩约束）后，从高位到低位严格按层级顺序排列：

```
63  62  61    54  53    48  47    40  39    32  31           0
┌─────┬───────┬─────────┬─────────┬─────────┬──────────────────┐
│预留 │ Market│MajorKind│MinorKind│DetailKind│   Attribute      │
│2bit │ 8bit  │  6bit   │  8bit   │  8bit   │   32bit          │
└─────┴───────┴─────────┴─────────┴─────────┴──────────────────┘

2 + 8 + 6 + 8 + 8 + 32 = 64
```

**层级语义**：

```
Market(交易所)
  ↓
MajorKind(大类)       → 股票/期货/基金/债券/指数/港股/外盘...
  ↓
MinorKind(子类)       → 股票: 主板A/主板B/中小板/创业板/科创板/北交所
                        期货: 期货/期货期权/套利合约
                        基金: ETF/LOF/封基
                        债券: 国债/可转债/公司债/企业债...
  ↓
DetailKind(细分)      → 期货: 品种(IF/CU/AL/SR... ~93个)
                        ETF:  类型(跨市场/跨境/债券/货币/商品...)
                        股票: (空)
  ↓
Attribute(属性标志)   → ST/停牌/融券/退市/注册制...
```

**各字段容量**：

| 字段 | 位数 | 最大值 | 当前预估用量 | 剩余 | 说明 |
|---|---|---|---|---|---|
| 预留 | 2 | — | 0 | 0 | p4delta 压缩约束，不可用 |
| Market | 8 | 256 | ~23 | 233 | 国内外交易所，远超需求 |
| MajorKind | 6 | 64 | ~8 | 56 | 股票/期货/基金/债券/指数/港股/外盘... |
| MinorKind | 8 | 256 | ~17 | 239 | 各大类的子类，最多基金~5个 |
| DetailKind | 8 | 256 | ~93 | 163 | 期货品种最多~93个，ETF类型~11个 |
| Attribute | 32 | 32 flags | ~27 | 5 | ST/停牌/融券/退市等位标志 |

**与旧布局的关键区别**：
1. **Market 移到最高位**（紧跟预留），符合"先市场"的层级逻辑
2. **Board 字段删除**，股票板块信息并入 MinorKind
3. **期货/期货期权/套利是 MinorKind**（不是独立的 MajorKind），MajorKind 只存大类
4. **DetailKind 扩到 8 位**（max 256），能装下 ~93 个期货品种
5. **字段顺序 = 层级顺序**，从高位到低位严格对应 Market → MajorKind → MinorKind → DetailKind → Attribute

#### 分类判断函数

| 函数 | 判断 |
|---|---|
| `isStock(id)` | MajorKind == STOCK |
| `isFuture(id)` | MajorKind == FUTURE && MinorKind == FUT_NORMAL |
| `isFutureOption(id)` | MajorKind == FUTURE && MinorKind == FUT_OPTION |
| `isFutureSpread(id)` | MajorKind == FUTURE && MinorKind == FUT_SPREAD |
| `isFund(id)` | MajorKind == FUND |
| `isBond(id)` | MajorKind == BOND |
| `isIndex(id)` | MajorKind == INDEX |
| `isETF(id)` | MajorKind == FUND && MinorKind == ETF |
| `futureVariety(id)` | DetailKind → 品种码（IF/CU/AL...） |

---

## 6. 最佳实践

### 线程安全
- 跨线程共享数据必须用 `RWMutex` + `WriteLock`/`ReadLock` 保护
- 禁止裸 `unordered_map`/`map` 并发读写
- 线程池任务中的共享对象必须加锁，不同市场可考虑 per-market 锁减少争用

### 文件管理
- 新增/移动 `.h`/`.cpp` 必须同步更新 `.vcxproj` 和 `.vcxproj.filters`
- 跨 DLL 引用必须在 vcxproj 的 `AdditionalDependencies` 中显式加 `.lib`

### 资源管理
- SVG 图标通过 `CImageCenter` 统一加载，禁止临时方案
- 新增 QSS 文件必须加入 `TradeKScope.qrc`，否则 `@import` 不生效
- 修改 .qss 后确认 .rcc 重新生成（检查时间戳）

### 内存管理
- 优先使用 `boost::shared_ptr`（`ptr` 前缀）
- 裸指针用 `p` 前缀，析构时用 `safeDeletePtr()`
- `boost::function` 判空用 `empty()`，禁止与 `nullptr` 比较

### UI 开发
- 颜色使用 `CLR_xxx` 枚举 + `TK_COLOR()` 宏，禁止硬编码 QColor
- QSS 中用 `{{CLR_xxx}}` 占位符，由 `CStyleSheetCenter` 自动解析
- 按钮图标用 SVG 矢量图，通过 `CImageCenter` 加载
- `CWidgetList` 的 `setFixedSize` 不调 `resize()`，`addFixedWidget` 前必须手动 `resize(w, h)`
