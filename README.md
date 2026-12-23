# qya-common

`qya-common` 提供进程间通讯、契约定义和能力路由等公共基础设施，用于多个本地进程之间的消息传递与能力调用。

## 模块组成

| 模块 | 说明 |
| --- | --- |
| `contract` | 公共产品与能力契约 |
| `ipc` | 子进程管理、管道与分帧读写 |
| `router` | 能力注册、查找与分发 |

## 系统要求

- Windows 10 / Windows 11（64 位）
- CMake 3.24 及以上
- Visual Studio 2022

## 构建

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

构建产物位于 `build/bin/Release/`。

## 测试

```powershell
ctest --test-dir build -C Release --output-on-failure
```

## 目录结构

```text
contract/      公共契约
core/          基础定义
ipc/           进程通讯
router/        能力路由
include/       对外头文件
tests/         测试
```

## 许可证

Apache License 2.0，详见 [LICENSE](LICENSE)。