# agent-router-mobile

**端侧 Agent 路由引擎 — [agent-router](../agent-router) 的移动端版本。**

> 同样的技能感知路由逻辑，零网络依赖，~130 KB 内存占用，纯 C 实现。

```text
"Analyze AI startup market in Africa and create a report"

  Step 1: Collect and gather required information
          → Web Search Agent   (web_search, data_collection, market_research)
  Step 2: Analyze and process the information
          → Analysis Agent     (analysis, trend_analysis, data_processing)
  Step 3: Generate the final output
          → Report Agent       (report_generation, writing, summarization)
```

## 与服务端版本的对比

| | agent-router (服务端) | agent-router-mobile (端侧) |
|---|---|---|
| 语言 | Go + Python + C++ | 纯 C (C99) |
| 任务分解 | LLM (HTTP 调用) | 内置规则引擎 / OpenCLAW 回调 |
| 存储 | Memory / PostgreSQL | 内存固定数组 (零 malloc) |
| 网络依赖 | 需要 | 不需要 |
| 内存占用 | ~50 MB+ | ~130 KB |
| 部署方式 | Docker / 独立服务 | 编译为 .a / .so 嵌入 App |

## 架构

```text
┌──────────────────────────────────────────────────────┐
│                  ArRouter (C core)                   │
│                                                      │
│  ┌──────────┐  ┌───────────┐  ┌───────┐  ┌───────┐ │
│  │ Registry │→ │Decomposer │→ │Matcher│→ │Ranker │ │
│  └──────────┘  └───────────┘  └───────┘  └───────┘ │
│        ↑         ↑ callback                         │
│   ar_register   OpenCLAW / 自定义 LLM               │
└──────────────────────────────────────────────────────┘
        ↕                      ↕
  ┌──────────┐          ┌──────────┐
  │ Android  │          │   iOS    │
  │ JNI      │          │ ObjC     │
  └──────────┘          └──────────┘
```

## 快速开始（桌面验证）

```bash
# 编译静态库 + 示例 + 测试
make

# 运行示例（和服务端 agent-router 同样的 demo 任务）
./demo

# 运行测试（15 个用例）
make test
```

预期输出：

```text
Registered 3 agents.

=== Workflow Plan (3 steps) ===

  Step 1: Collect and gather required information
          skills: web_search, data_collection, market_research
          -> Web Search Agent (web-search-001)  score=0.854  candidates=1

  Step 2: Analyze and process the information
          skills: analysis, trend_analysis, data_processing
          -> Analysis Agent (analysis-001)  score=0.843  candidates=1

  Step 3: Generate the final output
          skills: report_generation, writing, summarization
          -> Report Agent (report-001)  score=0.847  candidates=1
```

---

## Android 集成指南

> 前置条件：Android Studio + NDK（推荐 r25+）

### 方法一：源码集成（推荐）

**第 1 步 — 拷贝文件到你的 NDK 目录**

```
app/src/main/cpp/
├── include/agent_router.h      ← 从项目根目录 include/ 拷贝
├── src/                        ← 从项目根目录拷贝整个 src/
│   ├── internal.h
│   ├── registry.c
│   ├── decomposer.c
│   ├── matcher.c
│   ├── ranker.c
│   ├── planner.c
│   └── plugin_loader.c
├── jni_bridge.c                ← 从 bridge/android/ 拷贝
└── CMakeLists.txt              ← 从 bridge/android/example/app/src/main/cpp/ 拷贝
```

**第 2 步 — 配置 app/build.gradle**

```groovy
android {
    defaultConfig {
        ndk { abiFilters 'arm64-v8a', 'armeabi-v7a' }
        externalNativeBuild {
            cmake { cFlags '-std=c99 -O2' }
        }
    }
    externalNativeBuild {
        cmake { path 'src/main/cpp/CMakeLists.txt' }
    }
}
```

**第 3 步 — Java / Kotlin 侧调用**

项目已提供完整的 Java 封装类 `bridge/android/example/.../NativeRouter.java`，拷贝到你的项目中即可：

```java
// Java
try (NativeRouter router = new NativeRouter()) {
    router.registerAgent("web-search-001", "Web Search Agent",
            new String[]{"web_search", "data_collection", "market_research"},
            0.93f, 0.35f, 0.15f);

    router.registerAgent("analysis-001", "Analysis Agent",
            new String[]{"analysis", "trend_analysis", "data_processing"},
            0.91f, 0.40f, 0.20f);

    router.registerAgent("report-001", "Report Agent",
            new String[]{"report_generation", "writing", "summarization"},
            0.88f, 0.25f, 0.10f);

    // 也可以从 JSON 批量加载
    // router.loadAgentsFromJson(jsonString);

    String plan = router.plan(
        "Analyze AI startup market in Africa and create a report", true);
    Log.i("AgentRouter", plan);
}
```

```kotlin
// Kotlin
NativeRouter().use { router ->
    router.registerAgent("web-search-001", "Web Search Agent",
        arrayOf("web_search", "data_collection", "market_research"),
        0.93f, 0.35f, 0.15f)

    val plan = router.plan(
        "Analyze AI startup market in Africa and create a report", true)
    Log.i("AgentRouter", plan)
}
```

**第 4 步 — 运行验证**

在 Android Studio 中点 Run，Logcat 搜索 `AgentRouter` 即可看到规划结果（JSON 格式）。

### 方法二：预编译 .so 库

如果不想在项目里放 C 源码，可以预编译为共享库：

```bash
export NDK=~/Library/Android/sdk/ndk/<version>

# 编译 arm64-v8a
mkdir build-android && cd build-android
cmake -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_PLATFORM=android-21 \
      ..
make

# 产物 libagent_router.so → 放到 app/src/main/jniLibs/arm64-v8a/
```

如需同时支持 32 位设备，用 `-DANDROID_ABI=armeabi-v7a` 再编译一次。

### Android 注意事项

| 项目 | 说明 |
|---|---|
| 最低 API | 21 (Android 5.0) |
| 支持架构 | arm64-v8a, armeabi-v7a |
| 权限 | **无**（不需要网络、存储、任何权限） |
| 线程安全 | 每个线程使用独立的 `ArRouter` 实例即可 |
| .so 体积 | ~30 KB（strip 后） |

---

## iOS 集成指南

> 前置条件：Xcode 14+（需要完整 Xcode，不能只装 Command Line Tools）

### 方法一：源码集成（推荐）

**第 1 步 — 拖入文件到 Xcode 项目**

将以下文件拖入 Xcode 项目 navigator：

- `include/agent_router.h`
- `src/` 目录下所有 `.c` 和 `.h` 文件（共 7 个）
- `bridge/ios/objc_bridge.m`

**第 2 步 — 设置 Header Search Path**

Xcode → Build Settings → Header Search Paths → 添加：

```
$(SRCROOT)/include
$(SRCROOT)/src
```

（根据你实际放置文件的路径调整）

**第 3 步 — 配置 Bridging Header（Swift 项目）**

创建或使用已提供的 `BridgingHeader.h`：

```objc
#import "agent_router.h"
```

在 Build Settings → Swift Compiler → Objective-C Bridging Header 中设置路径。

**第 4 步 — Swift 侧调用**

```swift
let router = ARRouter()

// 注册 Agent
router.registerAgent(
    id: "web-search-001", name: "Web Search Agent",
    skills: ["web_search", "data_collection", "market_research"],
    successRate: 0.93, latency: 0.35, cost: 0.15)

router.registerAgent(
    id: "analysis-001", name: "Analysis Agent",
    skills: ["analysis", "trend_analysis", "data_processing"],
    successRate: 0.91, latency: 0.40, cost: 0.20)

router.registerAgent(
    id: "report-001", name: "Report Agent",
    skills: ["report_generation", "writing", "summarization"],
    successRate: 0.88, latency: 0.25, cost: 0.10)

// 也可以从 JSON 批量加载
// router.loadAgentsFromJSON(jsonString)

// 执行规划
if let plan = router.plan(
    task: "Analyze AI startup market in Africa and create a report",
    debugScores: true)
{
    guard let steps = plan["steps"] as? [[String: Any]] else { return }
    for (i, step) in steps.enumerated() {
        let task  = step["task"]       as? String ?? ""
        let agent = step["agent_name"] as? String ?? ""
        let score = step["score"]      as? Float  ?? 0
        print("Step \(i+1): \(task) → \(agent) (score=\(score))")
    }
}
```

**Objective-C 项目** 则无需桥接头，直接 `#import "objc_bridge.m"` 后使用 `ARRouter` 类。

### 方法二：预编译 .a 静态库

```bash
# 交叉编译为 iOS arm64 静态库
xcrun -sdk iphoneos clang -arch arm64 -std=c99 -O2 \
    -Iinclude -Isrc -c src/*.c
ar rcs libagent_router_ios.a *.o
rm *.o

# 如需支持模拟器（Apple Silicon Mac）
xcrun -sdk iphonesimulator clang -arch arm64 -std=c99 -O2 \
    -Iinclude -Isrc -c src/*.c
ar rcs libagent_router_sim.a *.o
rm *.o

# 合并为通用库（可选）
lipo -create libagent_router_ios.a libagent_router_sim.a \
     -output libagent_router_universal.a
```

将 `.a` 文件和 `agent_router.h` 拖入 Xcode 项目，在 Build Phases → Link Binary With Libraries 中确认已链接。

### iOS 注意事项

| 项目 | 说明 |
|---|---|
| 最低版本 | iOS 12.0 |
| 支持架构 | arm64（iPhone 5s 及以后所有机型） |
| 权限 | **无**（不需要网络、文件、任何权限） |
| App Store | 纯 C 静态库，无私有 API，审核无障碍 |
| .a 体积 | ~15 KB |

## 接入 OpenCLAW (端侧 LLM)

通过 `ar_set_decomposer` 替换内置的规则引擎：

```c
int my_openclaw_decomposer(const char *task,
                           const char **available_skills,
                           int skill_count,
                           ArSubTask *out_tasks,
                           int max_tasks,
                           void *user_data)
{
    // 调用 OpenCLAW API 进行任务分解
    // 将结果写入 out_tasks，返回子任务数量
}

ar_set_decomposer(router, my_openclaw_decomposer, NULL);
```

## API 参考

| 函数 | 说明 |
|---|---|
| `ar_router_create(config)` | 创建路由器实例（传 NULL 使用默认权重） |
| `ar_router_destroy(router)` | 销毁路由器 |
| `ar_register(router, agent)` | 注册一个 Agent |
| `ar_agent_count(router)` | 获取已注册 Agent 数量 |
| `ar_get_agent(router, id)` | 按 ID 查找 Agent |
| `ar_set_decomposer(router, fn, ctx)` | 设置自定义分解器 |
| `ar_plan(router, request, plan)` | 执行任务规划 |
| `ar_load_json(router, json)` | 从 JSON 字符串批量注册 Agent |

## 项目结构

```
Agent-client-router/
├── include/
│   └── agent_router.h              # 公共 API（唯一需要暴露的头文件）
├── src/
│   ├── internal.h                  # 内部共享类型
│   ├── registry.c                  # Agent 注册与存储
│   ├── decomposer.c                # 规则引擎任务分解（+ 回调钩子）
│   ├── matcher.c                   # 技能匹配召回
│   ├── ranker.c                    # 加权评分排序
│   ├── planner.c                   # 编排：分解 → 召回 → 排序 → 规划
│   └── plugin_loader.c             # JSON Agent 加载器
├── bridge/
│   ├── android/
│   │   ├── jni_bridge.c            # JNI 桥接层
│   │   └── example/                # 完整 Android 集成示例
│   │       └── app/
│   │           ├── build.gradle
│   │           └── src/main/
│   │               ├── cpp/CMakeLists.txt
│   │               └── java/.../NativeRouter.java
│   └── ios/
│       ├── objc_bridge.m           # Objective-C 桥接层
│       └── example/                # iOS 集成示例
│           ├── ARRouterDemo.swift
│           └── BridgingHeader.h
├── example/main.c                  # 桌面演示程序
├── test/test_router.c              # 测试用例（15 个）
├── CMakeLists.txt                  # 支持 NDK / Xcode 交叉编译
├── Makefile
└── README.md
```

## 内存占用

| 组件 | 大小 |
|---|---|
| ArRouter 结构体 (128 agents) | ~125 KB |
| 规划时栈内存峰值 | ~30 KB |
| 合计 | ~155 KB |

可通过调小 `AR_MAX_AGENTS` 进一步压缩。例如设为 32 时仅 ~35 KB。

## License

MIT
