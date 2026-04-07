# Android 集成步骤

## 方法一：拷贝源码进项目（推荐）

```
app/src/main/cpp/
├── include/agent_router.h      ← 从项目根目录拷贝
├── src/                        ← 从项目根目录拷贝整个 src/
│   ├── internal.h
│   ├── registry.c
│   ├── decomposer.c
│   ├── matcher.c
│   ├── ranker.c
│   ├── planner.c
│   └── plugin_loader.c
├── jni_bridge.c                ← 从 bridge/android/ 拷贝
└── CMakeLists.txt              ← 已提供
```

## 方法二：预编译 .so

```bash
# 需要先设置 NDK 路径
export NDK=~/Library/Android/sdk/ndk/<version>

# 编译 arm64
mkdir build-android && cd build-android
cmake -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_PLATFORM=android-21 \
      ../../../
make

# 产物: libagent_router.so → 放到 app/src/main/jniLibs/arm64-v8a/
```

## 验证

在 Android Studio 中：
1. 打开此目录作为项目
2. Sync Gradle
3. Run — Logcat 中搜索 "AgentRouter" 查看规划输出
