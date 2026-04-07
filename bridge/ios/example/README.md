# iOS 集成步骤

## 方法一：直接加入 Xcode 项目（推荐）

1. 将以下文件拖入 Xcode 项目：
   - `include/agent_router.h`
   - `src/` 下所有 `.c` 和 `.h` 文件
   - `bridge/ios/objc_bridge.m`

2. 设置 Header Search Path：
   - Build Settings → Header Search Paths → 添加 `include/` 和 `src/` 的路径

3. 创建 Bridging Header（如果是 Swift 项目）：
   - 使用提供的 `BridgingHeader.h`
   - Build Settings → Swift Compiler → Objective-C Bridging Header → 设置路径

4. 在 Swift 中使用：
   ```swift
   let router = ARRouter()
   router.registerAgent(id: "search-001", name: "Searcher",
                        skills: ["web_search"], successRate: 0.9,
                        latency: 0.3, cost: 0.1)
   let plan = router.plan(task: "Search and analyze data", debugScores: true)
   ```

## 方法二：预编译为 .a 静态库

```bash
# 用 Xcode 的 clang 交叉编译
xcrun -sdk iphoneos clang -arch arm64 -std=c99 -O2 \
    -Iinclude -Isrc -c src/*.c
ar rcs libagent_router_ios.a *.o
rm *.o

# 产物: libagent_router_ios.a → 拖入 Xcode 项目
```

## 支持的架构

- arm64 (iPhone 5s 及以后所有机型)
- 最低部署版本: iOS 12.0
