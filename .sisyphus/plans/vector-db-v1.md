# 向量数据库 V1 — HNSW 嵌入式 C/C++ 库

## TL;DR

> **Quick Summary**: 构建一个高度工程化的嵌入式向量数据库 C/C++ 库，基于 HNSW 索引算法，支持 float32/int8/binary 向量类型，L2/IP/Cosine 距离度量，实时插入删除，持久化存储，多线程并发读写，以及 x86/ARM SIMD 多平台优化。
>
> **Deliverables**:
> - `libvdb.so` / `libvdb.a` — 静态/动态库
> - `include/vdb/vdb.h` — 纯 C API 头文件
> - 完整的 Google Test 测试套件
> - Google Benchmark 性能基准
> - 示例程序 (`examples/basic_usage.cpp`)
> - CMake 构建系统 (多目标 SIMD dispatch)
>
> **Estimated Effort**: XL (20+ 任务，跨 6 个并行波次)
> **Parallel Execution**: YES — 6 waves, 最大并行度 7
> **Critical Path**: 类型系统 → 距离计算 → HNSW 核心插入 → 搜索 → 序列化 → 集成测试

---

## Context

### Original Request
> "做一个可以落地高度工程化的向量数据库，编程语言是 C/C++"

### Interview Summary
**Key Decisions**:
- **形态**: 嵌入式 C/C++ 库 (Library)，非服务端
- **索引**: HNSW (分层小世界图)
- **规模**: 千万级向量，dim 128-768，单机多核
- **更新**: 实时插入 + 删除
- **持久化**: 需要 (序列化 + WAL)
- **C++**: C++17 标准
- **SIMD**: x86 (AVX2/AVX-512) + ARM (NEON)
- **向量类型**: float32 + int8 (标量量化) + binary (汉明距离)
- **距离度量**: L2 + IP + Cosine
- **并发**: 多线程并发读写，全局 RWLock (V1)
- **Python绑定**: 不需要 (纯 C/C++ 库)
- **构建**: CMake (现代 targets-based)
- **测试**: TDD with Google Test
- **基准**: Google Benchmark
- **标量过滤**: 不需要 (纯向量搜索)

**Research Findings**:
- Faiss: CMake 3.24+, 多目标 SIMD dispatch, 分离 HNSW 图拓扑与向量存储
- USearch: CMake 3.11+, header-heavy, 编译时 SIMD
- HNSW 参数典型值: M=16-32, efConstruction=200-400, efSearch=50-200
- 持久化常见模式: 自定义二进制格式 + WAL append-only log
- 并发: 全局 RWLock 适合 V1 起步，Qdrant 使用更细粒度锁

### Metis Review
**Identified Gaps** (addressed with defaults):
- **最大维度硬限制**: dim <= 1024 (对齐到 64 字节边界)，超过返回错误
- **最大向量数**: V1 设计支持最多 10^8 (1亿) 向量，受内存限制 graceful error
- **删除语义**: 标记删除 (tombstone)，ID 在 compaction 前不重用
- **内存预算**: 不设硬限制，超出返回 ENOMEM 风格错误
- **内存映射**: V1 不使用 mmap，纯内存管理

---

## Work Objectives

### Core Objective
构建一个可用于中等规模生产的 HNSW 向量索引 C/C++ 库，具备完整的基础设施（构建系统、测试、基准、文档）。

### Concrete Deliverables
- `include/vdb/vdb.h` — C API 头文件（库的公共接口）
- `include/vdb/` — 内部 C++ 头文件（类型、距离、HNSW、存储、持久化）
- `src/` — 实现文件
- `tests/` — Google Test 测试 (单元 + 集成)
- `benchmarks/` — Google Benchmark 性能测试
- `examples/basic_usage.cpp` — 使用示例
- `CMakeLists.txt` — 根构建文件 + 子目录构建文件
- `README.md` — 项目文档

### Definition of Done
- [ ] 所有 `bun test` (TODO: cmake --build + ctest) 测试通过
- [ ] 基准测试可运行且结果可复现
- [ ] 示例程序可正常编译运行
- [ ] 支持 float32/int8/binary 三种向量类型的 HNSW 索引
- [ ] 支持 L2/IP/Cosine 三种距离度量
- [ ] 通过 TDD 验证所有核心操作 (add/search/remove/save/load)

### Must Have
- HNSW 索引支持实时插入、搜索、删除
- SIMD 加速距离计算 (AVX2/AVX-512/NEON + 标量回退)
- 序列化持久化 + WAL 崩溃安全
- 多线程并发读写安全
- CMake 构建系统支持库 + 测试 + 基准三个目标
- 纯 C API 对外接口

### Must NOT Have (Guardrails)
- **无分布式**: 不做分布式版本，专注单机嵌入式库
- **无网络服务**: 不提供 gRPC/REST 接口
- **无标量过滤**: 不做 metadata 混合查询
- **无 mmap**: V1 纯内存，不做内存映射文件
- **无 Python 绑定**: 不生成 pybind11/json 绑定（可后续迭代）
- **无 GPU**: 不做 CUDA 版本
- **无图库依赖**: 核心依赖最小化（仅 Google Test/Benchmark 为 dev 依赖）

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: NO (new project)
- **Automated tests**: YES (TDD with Google Test)
- **Framework**: Google Test (C++), Google Benchmark (perf)
- **TDD Workflow**: Each feature task follows RED (failing test) → GREEN (minimal impl) → REFACTOR

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.sisyphus/evidence/task-{N}-{scenario}.{ext}`.

- **C/C++ 库**: 使用 Bash 编译 + 运行测试二进制，断言输出
- **单元测试**: `ctest --output-on-failure` 验证所有测试通过
- **基准测试**: `./bench_vdb --benchmark_min_time=0.1` 验证基准可运行
- **示例程序**: 编译 + 运行示例，验证输出符合预期

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation — 5 并行任务):
├── Task 1: CMake 构建系统 + 项目脚手架
├── Task 2: 核心类型系统 (Vector, DistanceMetric, Config)
├── Task 3: Google Test 基础设施 + 冒烟测试
├── Task 4: 距离计算接口 + 标量回退实现
└── Task 5: SIMD 检测 + 运行时调度框架

Wave 2 (核心数据结构和距离实现 — 6 并行任务, 依赖 Wave 1 类型):
├── Task 6: 向量存储引擎 (VectorStorage)
├── Task 7: HNSW 图拓扑核心
├── Task 8: RWLock + 并发原语
├── Task 9: x86 SIMD 距离实现 (AVX2 + AVX-512)
├── Task 10: ARM NEON 距离实现
└── Task 11: 内存池 (GraphNodePool)

Wave 3 (HNSW 操作算法 — 4 任务, 依赖 Wave 2):
├── Task 12: HNSW 插入算法 (Insert)
├── Task 13: HNSW 搜索算法 (Search)
├── Task 14: HNSW 删除算法 (Remove)
└── Task 15: 距离运行时调度集成 (Runtime Dispatch)

Wave 4 (持久化 — 3 并行任务, 依赖 Wave 2 + Wave 3):
├── Task 16: 序列化格式 + Save/Load
├── Task 17: WAL (Write-Ahead Log)
└── Task 18: 崩溃恢复 (Recovery)

Wave 5 (集成 — 4 并行任务, 依赖 Wave 3 + Wave 4):
├── Task 19: 公共 C API (vdb.h)
├── Task 20: 集成测试
├── Task 21: 性能基准测试
└── Task 22: 文档 + 示例

Wave FINAL (验证 — 4 并行审查):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Real manual QA (unspecified-high)
└── Task F4: Scope fidelity check (deep)
-> 展示结果 -> 获取用户显式确认

Critical Path: T1 → T2 → T6 → T7 → T12 → T13 → T16 → T19 → T20 → F1-F4
Parallel Speedup: ~60% faster than sequential
Max Concurrent: 6 (Wave 2)
```

### Dependency Matrix
```
T1  (CMake):          -                     → blocks: T3, T5, T19, T20
T2  (Types):          -                     → blocks: T4, T5, T6, T7, T8, T11
T3  (GTest setup):    -                     → blocks: all test tasks
T4  (Distance iface): T2                    → blocks: T9, T10
T5  (SIMD dispatch):  T1, T2                → blocks: T9, T10, T15
T6  (VectorStorage):  T2                    → blocks: T12, T13, T14
T7  (HNSW graph):     T2, T11               → blocks: T12, T13, T14
T8  (RWLock):         T2                    → blocks: T12, T13, T14
T9  (x86 SIMD):       T1, T4, T5            → blocks: T15
T10 (ARM SIMD):       T1, T4, T5            → blocks: T15
T11 (Memory pool):    T2                    → blocks: T7
T12 (HNSW Insert):    T6, T7, T8, T15       → blocks: T14, T16, T17
T13 (HNSW Search):    T6, T7, T8, T15       → blocks: T19, T20
T14 (HNSW Remove):    T6, T7, T8, T12       → blocks: T20
T15 (Runtime Dispatch): T9, T10              → blocks: T12, T13
T16 (Serialize):      T6, T7, T12            → blocks: T19, T20
T17 (WAL):            T6, T12                → blocks: T18
T18 (Recovery):       T16, T17               → blocks: T20
T19 (C API):          T1, T13, T16           → blocks: T20, T22
T20 (Integration):    T13, T14, T16, T18     → blocks: F1-F4
T21 (Benchmarks):     T3, T12, T13, T14      → blocks: (none, independent)
T22 (Docs+Examples):  T19                    → blocks: (none)
F1-F4:                ALL                    → blocks: done
```

### Agent Dispatch Summary
- **Wave 1**: 5 agents → `unspecified-high` (T1-T5)
- **Wave 2**: 6 agents → `unspecified-high` (T6-T11)
- **Wave 3**: 4 agents → `deep` (T12-T15)
- **Wave 4**: 3 agents → `unspecified-high` (T16-T18)
- **Wave 5**: 4 agents → `unspecified-high`/`writing` (T19-T22)
- **Wave FINAL**: 4 agents → `oracle`/`unspecified-high`/`deep` (F1-F4)

---

## TODOs

### Wave 1: Foundation (5 并行任务)

- [ ] 1. **CMake 构建系统 + 项目脚手架**

  **What to do**:
  - 创建根目录 `CMakeLists.txt`，`cmake_minimum_required(VERSION 3.15)`
  - `project(vdb VERSION 0.1.0 LANGUAGES C CXX)`
  - 设置 `CMAKE_CXX_STANDARD 17`
  - 创建子目录: `src/`, `include/vdb/`, `tests/`, `benchmarks/`, `examples/`
  - 每个子目录创建 `CMakeLists.txt`
  - 创建 `src/CMakeLists.txt`: `add_library(vdb SHARED ...)` + `add_library(vdb_static STATIC ...)`
  - 创建 `tests/CMakeLists.txt`: `add_executable(test_vdb ...)` + `target_link_libraries(test_vdb GTest::GTest vdb_static)` + `gtest_discover_tests(test_vdb)`
  - 创建 `benchmarks/CMakeLists.txt`: `add_executable(bench_vdb ...)` + `target_link_libraries(bench_vdb benchmark::benchmark vdb_static)`
  - 创建 `examples/CMakeLists.txt`: `add_executable(basic_usage ...)` + `target_link_libraries(basic_usage vdb)`
  - 使用 `find_package(GTest REQUIRED)` 和 `find_package(benchmark REQUIRED)`
  - 创建 `.gitignore` (build/, *.o, *.so, *.a)
  - 创建 `README.md` (项目简介、构建说明、API 概览)
  - **TDD**: 先写一个 CMake configure 测试脚本验证 `cmake -S . -B build` 成功

  **Must NOT do**:
  - 不要添加任何非必要的第三方依赖
  - 不要使用 subdirectory 以外的构建结构
  - 不要提交编译产物

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: 需要从零搭建完整 CMake 构建系统，涉及多目标、外部依赖发现、install 规则等
  - **Skills**: `[]`
    - 不需要特殊 skill

  **Parallelization**: YES | Wave 1 (with T2, T3) | Blocks: T3, T5, T19, T20 | Blocked By: None

  **References**:
  - Faiss `CMakeLists.txt` 模式: 多 SIMD 目标 + GPU 可选
  - USearch `CMakeLists.txt` 模式: 简单 C/C++ 库, option 控制 test/bench 构建

  **Acceptance Criteria**:
  - [ ] `cmake -S . -B build` 成功返回 0
  - [ ] `cmake --build build` 成功，生成 `libvdb.so`/`libvdb.a`
  - [ ] `ctest --test-dir build` 成功运行冒烟测试

  **QA Scenarios**:
  ```
  Scenario: Production build from scratch
    Tool: Bash
    Preconditions: Clean checkout, no build/ directory
    Steps:
      1. cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
      2. cmake --build build -j$(nproc)
      3. ls build/src/libvdb.so  # verify shared library exists
      4. ls build/src/libvdb_static.a  # verify static library exists
    Expected Result: Both .so and .a libraries are produced
    Evidence: .sisyphus/evidence/task-1-build-success.txt

  Scenario: Debug build with tests
    Tool: Bash
    Preconditions: Clean checkout
    Steps:
      1. cmake -S . -B build_debug
      2. cmake --build build_debug -j$(nproc)
      3. ctest --test-dir build_debug --output-on-failure
    Expected Result: All tests pass (at minimum the smoke test)
    Evidence: .sisyphus/evidence/task-1-ctest-pass.txt
  ```

  **Commit**: YES | Message: `feat(infra): CMake build system with multi-target and test support` | Files: CMakeLists.txt, src/CMakeLists.txt, tests/CMakeLists.txt, benchmarks/CMakeLists.txt, examples/CMakeLists.txt, .gitignore, README.md

- [ ] 2. **核心类型系统**

  **What to do**:
  - 创建 `include/vdb/types.h`
  - 定义 `vdb::idx_t` (64-bit signed integer, 向量 ID)
  - 定义 `enum class StorageType : uint8_t { Float32, Int8, Binary }` 
  - 定义 `enum class DistanceMetric : uint8_t { L2, IP, Cosine, Hamming }`
  - 定义 `struct IndexConfig`:
    - `StorageType storage_type = StorageType::Float32`
    - `DistanceMetric metric = DistanceMetric::L2`
    - `size_t dimension = 128` (max 1024)
    - `size_t M = 16` (HNSW 参数)
    - `size_t ef_construction = 200`
    - `size_t ef_search = 100`
    - `size_t max_elements = 1000000` (默认百万)
    - `bool enable_wal = true`
  - 定义枚举转字符串辅助函数
  - 定义 `struct IndexStats` (向量数、层数、内存使用)
  - **TDD**: 先写测试验证类型创建、枚举转换、Config 默认值

  **Must NOT do**:
  - 不要引入 STL 以外的头文件
  - Config 不要超过 15 个字段

  **Parallelization**: YES | Wave 1 (with T1, T3) | Blocks: T4, T5, T6, T7, T8, T11 | Blocked By: None

  **Acceptance Criteria**:
  - [ ] types.h 可被 C++17 编译，不依赖外部头文件
  - [ ] 所有枚举值正确且可转换
  - [ ] Config 默认值符合规范

  **QA Scenarios**:
  ```
  Scenario: Type system compiles and basic usage
    Tool: Bash
    Preconditions: Build system exists (T1)
    Steps:
      1. Create minimal test: include types.h, create IndexConfig, check defaults
      2. cmake --build build -j$(nproc)
      3. Run test_vdb --gtest_filter="*Types*"
    Expected Result: All type system tests pass
    Evidence: .sisyphus/evidence/task-2-types-pass.txt

  Scenario: Config validation
    Tool: Bash
    Preconditions: Build exists
    Steps:
      1. Test that dim > 1024 returns error
      2. Test that M > 128 returns error
    Expected Result: Validation catches out-of-range values
    Evidence: .sisyphus/evidence/task-2-config-validation.txt
  ```

  **Commit**: YES (group with T1) | Files: include/vdb/types.h

- [ ] 3. **Google Test 基础设施 + 冒烟测试**

  **What to do**:
  - 确保 `tests/CMakeLists.txt` 使用 `find_package(GTest)` 或 `FetchContent` 下载 Google Test
  - 创建 `tests/test_main.cpp`: 仅包含 `main()` 调用 GTest 的 RUN_ALL_TESTS
  - 创建 `tests/test_types.cpp`: 测试类型系统基本功能
  - 创建 `tests/test_distance.cpp` (空壳, T4 后填充)
  - 配置 `ctest` 使得 `cmake --build build && ctest` 工作
  - **TDD**: 先写一个断言 `EXPECT_EQ(1, 1)` 确保 GTest 链接正确

  **Must NOT do**:
  - 不要修改 GTest 源码

  **Parallelization**: YES | Wave 1 (with T1, T2) | Blocks: all test tasks | Blocked By: T1

  **Acceptance Criteria**:
  - [ ] GTest 自动下载或发现的配置
  - [ ] `ctest` 运行 0 失败
  - [ ] 至少 2 个测试用例存在

  **Commit**: YES (group with T1) | Files: tests/test_main.cpp, tests/test_types.cpp

  **QA Scenarios**:
  ```
  Scenario: GTest framework works
    Tool: Bash
    Preconditions: Build system exists
    Steps:
      1. cmake -S . -B build
      2. cmake --build build -j$(nproc)
      3. ctest --test-dir build --output-on-failure
    Expected Result: All 0 tests pass (smoke test exists)
    Evidence: .sisyphus/evidence/task-3-gtest-smoke.txt
  ```

- [ ] 4. **距离计算接口 + 标量回退实现**

  **What to do**:
  - 创建 `include/vdb/distance.h`
  - 定义抽象基类 `class DistanceComputer`:
    - `virtual float compute(const float* a, const float* b, size_t dim) const = 0`
    - `virtual float compute_int8(const int8_t* a, const int8_t* b, size_t dim) const`
    - `virtual int compute_binary(const uint8_t* a, const uint8_t* b, size_t bytes) const`
    - `virtual DistanceMetric metric() const = 0`
  - 定义 `class L2Distance : public DistanceComputer`
  - 定义 `class IPDistance : public DistanceComputer`
  - 定义 `class CosineDistance : public DistanceComputer` (归一化后使用 IP)
  - 定义 `class HammingDistance : public DistanceComputer` (用于 binary)
  - 创建 `src/distance_scalar.cpp`: 纯 C++ 标量实现 (无 SIMD)
  - 标量 L2: `sqrt(sum((a[i]-b[i])^2))`
  - 标量 IP: `sum(a[i]*b[i])`
  - 标量 Cosine: `1.0 - sum(a[i]*b[i]) / (sqrt(sum(a[i]^2)) * sqrt(sum(b[i]^2)))`
  - 标量 Hamming: `popcount(a[i] ^ b[i])` (使用 `__builtin_popcountll`)
  - 创建工厂函数 `std::unique_ptr<DistanceComputer> create_distance(DistanceMetric metric)`
  - **TDD**: 先写测试验证所有距离计算的正确性（与已知结果对比）

  **Must NOT do**:
  - 不要在标量实现中使用 SIMD intrinsics
  - 不要使用 Eigen 或其他线性代数库

  **Parallelization**: YES | Wave 1 (with T2, T5) | Blocks: T9, T10 | Blocked By: T2

  **Acceptance Criteria**:
  - [ ] 三种距离计算通过已知结果验证
  - [ ] Cosine 距离 = 1.0 - cosine_similarity 符合预期
  - [ ] Hamming 距离正确计算 bit 差异

  **QA Scenarios**:
  ```
  Scenario: L2 distance correctness
    Tool: Bash
    Preconditions: T2 types exist
    Steps:
      1. Create vector a = {1,2,3}, b = {4,5,6}
      2. Expected L2 = sqrt(27) ≈ 5.196
      3. Run distance test
    Expected Result: compute(a,b,3) ≈ 5.196 (tolerance 1e-5)
    Evidence: .sisyphus/evidence/task-4-l2-correct.txt

  Scenario: Cosine distance correctness
    Tool: Bash
    Steps:
      1. Create vectors with known angle
      2. Verify Cosine = 1 - cos(angle)
    Expected Result: Correct within 1e-5 tolerance
    Evidence: .sisyphus/evidence/task-4-cosine-correct.txt

  Scenario: Empty edge case
    Tool: Bash
    Steps:
      1. dim=0 or nullptr handling
    Expected Result: Graceful error (return 0 or NaN documented)
    Evidence: .sisyphus/evidence/task-4-edge-cases.txt
  ```

  **Commit**: YES (group T1-T5) | Files: include/vdb/distance.h, src/distance_scalar.cpp

- [ ] 5. **SIMD 检测 + 运行时调度框架**

  **What to do**:
  - 创建 `include/vdb/simd.h`
  - 定义 `enum class SimdLevel : uint8_t`:
    - `Scalar`, `SSE42` (x86 baseline), `AVX2`, `AVX512`, `NEON`
  - 实现 `SimdLevel detect_simd_level()`:
    - x86: 使用 `__builtin_cpu_supports("avx2")` / `"avx512f"` 等
    - ARM: 编译时 `#ifdef __ARM_NEON` (运行时检测在 ARM Linux 较复杂, V1 编译时确定)
  - 创建 `include/vdb/distance_factory.h`
  - 实现距离工厂，根据 SIMD 级别返回适当优化过的 `DistanceComputer`:
    - `std::unique_ptr<DistanceComputer> create_optimized_distance(DistanceMetric metric, SimdLevel level)`
  - 实现自动降级逻辑: 请求 AVX512 但硬件不支持 → 降级到 AVX2 → 降级到标量
  - **TDD**: 写测试验证 SIMD 检测逻辑 + 降级逻辑（在无 SIMD 的 CPU 上应返回标量）

  **Must NOT do**:
  - 不要内联具体的 SIMD 距离计算（只在 T9/T10 实现）
  - 不要使用第三方 CPU 检测库

  **Parallelization**: YES | Wave 1 (with T2, T4) | Blocks: T9, T10, T15 | Blocked By: T1, T2

  **QA Scenarios**:
  ```
  Scenario: SIMD detection works
    Tool: Bash
    Preconditions: Build system + types exist
    Steps:
      1. Run SIMD detection test
      2. Verify level is detected (at least Scalar)
    Expected Result: Detection returns valid SimdLevel
    Evidence: .sisyphus/evidence/task-5-simd-detect.txt

  Scenario: Graceful degradation
    Tool: Bash
    Steps:
      1. Request AVX512 distance on non-AVX512 system
      2. Verify it falls back to next available level
    Expected Result: Never crashes, always returns valid computer
    Evidence: .sisyphus/evidence/task-5-degradation.txt
  ```

  **Commit**: YES (group T1-T5) | Files: include/vdb/simd.h, include/vdb/distance_factory.h, src/simd_detect.cpp

### Wave 2: 核心数据结构和距离实现 (6 并行任务)

- [ ] 6. **向量存储引擎 (VectorStorage)**

  **What to do**:
  - 创建 `include/vdb/storage.h` + `src/storage.cpp`
  - 定义 `class VectorStorage`:
    - `Status add_vector(idx_t id, const float* vector, size_t dim)` — 添加 float32 向量
    - `Status add_vector_int8(idx_t id, const int8_t* vector, size_t dim)` — 添加 int8 向量
    - `Status add_vector_binary(idx_t id, const uint8_t* vector, size_t bytes)` — 添加 binary 向量
    - `const float* get_vector(idx_t id) const` — 获取 float32 向量
    - `Status remove_vector(idx_t id)` — 标记删除
    - `size_t size() const` — 当前向量数
    - `bool contains(idx_t id) const` — ID 是否存在
    - `void clear()` — 清空
  - 内部使用 `std::vector<float>` 存储 float32 向量（连续布局，ID→index 映射）
  - int8 和 binary 使用独立的 `std::vector`
  - 支持 `StorageType` 混合: 一个索引实例可以用一种主要存储类型
  - ID 映射表: `std::unordered_map<idx_t, size_t>` (ID → 内部索引)
  - 反向映射: `std::vector<idx_t>` (内部索引 → ID)
  - 删除: 使用 `std::vector<bool> deleted_` 标记，不立即回收空间
  - **TDD**: 先写测试验证添加、读取、删除、ID 映射正确性

  **Must NOT do**:
  - 不要实现自动压缩回收（V1 不做 compaction）
  - 不要使用 mmap

  **Parallelization**: YES | Wave 2 (with T7, T8, T9, T10, T11) | Blocks: T12, T13, T14 | Blocked By: T2

  **Acceptance Criteria**:
  - [ ] 添加 1000 个向量后 size() == 1000
  - [ ] 读取已添加向量与原始数据逐字节匹配
  - [ ] 删除后 contains() 返回 false
  - [ ] ID 到向量的映射正确

  **QA Scenarios**:
  ```
  Scenario: Add and retrieve vectors
    Tool: Bash
    Preconditions: Build system works
    Steps:
      1. Add 10 float32 vectors of dim 128
      2. Read back each and compare
    Expected Result: All vectors match exactly
    Evidence: .sisyphus/evidence/task-6-add-retrieve.txt

  Scenario: Delete marks and ID tracking
    Tool: Bash
    Steps:
      1. Add 100 vectors, verify IDs
      2. Delete 50 of them
      3. Query deleted IDs - should fail
      4. Query remaining IDs - should succeed
    Expected Result: Deleted IDs are properly tracked
    Evidence: .sisyphus/evidence/task-6-delete.txt
  ```

  **Commit**: YES (group with Wave 2) | Files: include/vdb/storage.h, src/storage.cpp

- [ ] 7. **HNSW 图拓扑核心**

  **What to do**:
  - 创建 `include/vdb/hnsw_graph.h` + `src/hnsw_graph.cpp`
  - 定义 `struct HNSWNode`:
    - `std::vector<idx_t> neighbors` (每个方向的邻居列表，按层)
    - 实际实现: 按层存储，`std::vector<std::vector<idx_t>> neighbors_by_level_`
    - 层数: `int level_`
  - 定义 `class HNSWGraph`:
    - `idx_t add_node(int level)` — 添加节点，返回 ID
    - `void add_link(idx_t from, idx_t to, int level)` — 添加双向链接
    - `const std::vector<idx_t>& get_neighbors(idx_t id, int level) const`
    - `int get_level(idx_t id) const`
    - `idx_t get_entry_point() const`
    - `void set_entry_point(idx_t id)`
    - `int get_max_level() const`
    - `size_t size() const`
  - 使用 T11 的内存池分配节点 (或 `std::vector<HNSWNode>` 连续存储)
  - 随机层生成: `random_level()` 使用指数衰减 `exp(-level / level_mult)`
  - **TDD**: 先写测试验证图结构正确性

  **Must NOT do**:
  - 不要在 Graph 类中包含搜索/插入逻辑（只做数据存储）
  - 不要使用锁（线程安全由上层通过 RWLock 保证）

  **Parallelization**: YES | Wave 2 (with T6, T8, T11) | Blocks: T12, T13, T14 | Blocked By: T2, T11

  **Acceptance Criteria**:
  - [ ] 添加 1000 个节点，图结构正确
  - [ ] 连接双向链路的对称性
  - [ ] 层的指数分布正确

  **QA Scenarios**:
  ```
  Scenario: Node addition and level distribution
    Tool: Bash
    Preconditions: Types exist
    Steps:
      1. Add 10000 nodes with random_level()
      2. Check level distribution is exponential
      3. Verify entry point is set
    Expected Result: Level distribution follows exp(-level/ln(M))
    Evidence: .sisyphus/evidence/task-7-level-distribution.txt

  Scenario: Bidirectional links
    Tool: Bash
    Steps:
      1. Add two nodes, link them bidirectionally
      2. Check both directions exist
    Expected Result: link(a,b,level) → get_neighbors(a,level) contains b and vice versa
    Evidence: .sisyphus/evidence/task-7-bidirectional.txt
  ```

  **Commit**: YES (group with Wave 2) | Files: include/vdb/hnsw_graph.h, src/hnsw_graph.cpp

- [ ] 8. **RWLock + 并发原语**

  **What to do**:
  - 创建 `include/vdb/concurrent.h`
  - 定义 `class RWLock` 封装 `std::shared_mutex`：
    - `void lock_read()` / `void unlock_read()`
    - `void lock_write()` / `void unlock_write()`
  - 定义 RAII 包装器:
    - `class ReadLock` (构造时 lock_read, 析构 unlock_read)
    - `class WriteLock` (构造时 lock_write, 析构 unlock_write)
  - 定义 `class AtomicCounter` 封装 `std::atomic<size_t>`：
    - `increment()`, `decrement()`, `load()`, `store()`
  - 定义 `class alignas(64) PaddedCounter`：伪共享避免的计数器
  - 创建 `src/concurrent.cpp` (主要是模板实例化)
  - **TDD**: 写测试验证 RWLock 互斥正确性（多线程读不阻塞，写阻塞读）

  **Must NOT do**:
  - 不要自己实现锁（使用 C++17 std::shared_mutex）
  - 不要实现无锁数据结构（V1 不做 lock-free）

  **Parallelization**: YES | Wave 2 (with T6, T7) | Blocks: T12, T13, T14 | Blocked By: T2

  **Acceptance Criteria**:
  - [ ] 多线程读不互相阻塞
  - [ ] 写操作阻塞所有读
  - [ ] RAII 包装器正确释放

  **QA Scenarios**:
  ```
  Scenario: Concurrent reads non-blocking
    Tool: Bash
    Preconditions: Build system exists
    Steps:
      1. Spawn 4 threads all holding read lock
      2. Verify all proceed concurrently (no blocking)
    Expected Result: All readers complete in parallel
    Evidence: .sisyphus/evidence/task-8-concurrent-read.txt

  Scenario: Write blocks readers
    Tool: Bash
    Steps:
      1. Thread 1 acquires write lock, sleeps 100ms
      2. Thread 2 tries to acquire read lock
      3. Verify reader is blocked until writer releases
    Expected Result: Write lock correctly blocks reads
    Evidence: .sisyphus/evidence/task-8-write-blocks.txt
  ```

  **Commit**: YES (group with Wave 2) | Files: include/vdb/concurrent.h, src/concurrent.cpp

- [ ] 9. **x86 SIMD 距离实现 (AVX2 + AVX-512)**

  **What to do**:
  - 创建 `src/distance_avx2.cpp` (用 `#ifdef __AVX2__` 保护)
  - 创建 `src/distance_avx512.cpp` (用 `#ifdef __AVX512F__` 保护)
  - 实现 AVX2 L2 距离:
    - 使用 `_mm256_sub_ps` + `_mm256_fmadd_ps` + `_mm256_hadd_ps` 做差平方和
    - 处理余量 (dim 不是 8 的倍数时用 maskload)
  - 实现 AVX2 IP (内积):
    - 使用 `_mm256_dp_ps` (DPPS) 或 `_mm256_mul_ps` + 水平加
  - 实现 AVX-512 L2 和 IP:
    - 使用 `_mm512_sub_ps` + `_mm512_fmadd_ps` + `_mm512_reduce_add_ps`
    - 处理余量（masked load）
  - int8 距离: 使用 `_mm256_maddubs_epi16` / `_mm512_dpbusd_epi32`
  - binary 距离: 使用 popcount SIMD 或 `_popcnt64`
  - 每个实现文件编译为单独的目标，在 CMake 中分别设置编译 flags (`-mavx2`, `-mavx512f`)
  - **TDD**: 先写测试验证 SIMD 结果与标量实现完全一致

  **Must NOT do**:
  - 不要使用 inline assembly，只用 intrinsics
  - 不要混用 AVX2 和 AVX-512 指令（分文件编译）

  **Parallelization**: YES | Wave 2 (with T6, T7, T8, T10, T11) | Blocks: T15 | Blocked By: T1, T4, T5

  **Acceptance Criteria**:
  - [ ] AVX2 距离与标量距离在 1e-5 内一致
  - [ ] AVX-512 距离与标量距离在 1e-5 内一致
  - [ ] 处理余量维度正确
  - [ ] int8 和 binary 距离正确

  **QA Scenarios**:
  ```
  Scenario: AVX2 matches scalar for L2
    Tool: Bash
    Preconditions: SIMD dispatch framework exists
    Steps:
      1. Generate 100 random vector pairs of dim 128
      2. Compute L2 with scalar and AVX2
      3. Compare results
    Expected Result: All results match within 1e-5
    Evidence: .sisyphus/evidence/task-9-avx2-l2-match.txt

  Scenario: AVX-512 matches scalar for IP
    Tool: Bash (on AVX-512 capable hardware skip otherwise)
    Steps:
      1. Same approach as above for IP
    Expected Result: Results match within 1e-5
    Evidence: .sisyphus/evidence/task-9-avx512-ip-match.txt
  ```

  **Commit**: YES (group with Wave 2) | Files: src/distance_avx2.cpp, src/distance_avx512.cpp

- [ ] 10. **ARM NEON 距离实现**

  **What to do**:
  - 创建 `src/distance_neon.cpp` (用 `#ifdef __ARM_NEON` 保护)
  - 实现 NEON L2 距离:
    - 使用 `vsubq_f32` + `vfmaq_f32` + `vpaddq_f32` 做差平方和
    - 处理余量（使用 `vld1q_f32` 的尾部加载或标量回退）
  - 实现 NEON IP (内积):
    - 使用 `vmulq_f32` + `vpaddq_f32`
  - 实现 NEON Cosine: 归一化后使用 IP
  - int8 距离: 使用 `vdot_s32` (ARMv8.4+) 或 `vmull_s8`
  - binary Hamming: 使用 `vcntq_u8` (NEON popcount)
  - CMake：为目标设置 `-march=armv8-a+simd` 编译标志
  - **TDD**: 写测试验证 NEON 结果与标量实现一致

  **Must NOT do**:
  - 不要使用 x86 intrinsics 在 ARM 文件中
  - 不要假设 ARMv8.4 特性（用编译时 feature 检测）

  **Parallelization**: YES | Wave 2 (with T6-T9, T11) | Blocks: T15 | Blocked By: T1, T4, T5

  **Acceptance Criteria**:
  - [ ] NEON 距离与标量距离在 1e-5 内一致
  - [ ] 在不同余量大小下正确

  **QA Scenarios**:
  ```
  Scenario: NEON matches scalar for all metrics
    Tool: Bash
    Preconditions: Build on ARM or with NEON flags
    Steps:
      1. Generate 100 random vector pairs, dim varied (64, 128, 200, 256)
      2. Compute all 3 metrics with NEON and scalar
      3. Compare
    Expected Result: All metrics match within 1e-5
    Evidence: .sisyphus/evidence/task-10-neon-match.txt
  ```

  **Commit**: YES (group with Wave 2) | Files: src/distance_neon.cpp

- [ ] 11. **内存池 (GraphNodePool)**

  **What to do**:
  - 创建 `include/vdb/pool.h` + `src/pool.cpp`
  - 定义 `class GraphNodePool`:
    - `idx_t allocate()` — 分配一个新节点 ID
    - `void deallocate(idx_t id)` — 释放节点 ID
    - `size_t capacity() const` — 当前容量
    - `void reserve(size_t n)` — 预分配
  - 内部使用 `std::vector` + 空闲列表 (free list):
    - 连续内存 + `std::vector<size_t> free_list_` (回收的 ID)
    - 分配: 优先从 free_list_ 取，否则从 vector 尾部增长
  - 内存对齐: 确保节点结构体对齐到 cache line (64 bytes)
  - 支持预分配: `reserve(max_elements)` 避免频繁 realloc
  - **TDD**: 写测试验证分配/释放/重用

  **Must NOT do**:
  - 不要使用 `malloc` 单独分配每个节点（pool 核心价值是减少碎片）
  - 不要实现 slab/mmap 等复杂内存管理

  **Parallelization**: YES | Wave 2 (with T6-T10) | Blocks: T7 | Blocked By: T2

  **QA Scenarios**:
  ```
  Scenario: Allocation and reuse
    Tool: Bash
    Preconditions: Types exist
    Steps:
      1. Allocate 1000 nodes, release 500
      2. Allocate again — check freed IDs are reused first
    Expected Result: New allocations come from free list before growing
    Evidence: .sisyphus/evidence/task-11-pool-reuse.txt

  Scenario: Reserve prevents fragmentation
    Tool: Bash
    Steps:
      1. reserve(100000)
      2. Allocate 100000, verify no reallocation needed
    Expected Result: capacity >= 100000, no growth
    Evidence: .sisyphus/evidence/task-11-pool-reserve.txt
  ```

  **Commit**: YES (group with Wave 2) | Files: include/vdb/pool.h, src/pool.cpp

### Wave 3: HNSW 操作算法 (4 任务, 依赖 Wave 2)

- [ ] 12. **HNSW 插入算法**

  **What to do**:
  - 创建 `include/vdb/hnsw.h` + `src/hnsw_insert.cpp`
  - 实现核心插入算法 (遵循 Malkov & Yashunin HNSW 论文):
    - 从 entry point 开始搜索，逐层找到最近的 neighbor
    - 在底层 (level 0) 找到 M 个最近的 neighbors
    - 在每一层建立双向连接
    - 使用 `ef_construction` 参数控制搜索宽度
  - 定义 `class HNSWIndex` (顶层索引类):
    - `Status add(idx_t id, const float* vector, size_t dim)` — 添加并索引
    - 内部调用 `VectorStorage::add_vector()` + HNSW 图链接
    - 使用全局 RWLock (WriteLock) 保护并发插入
  - **TDD**: 写测试验证插入后搜索能正确召回

  **Must NOT do**:
  - 不要在一次插入中持锁时间过长（考虑分拆为多个小锁操作）
  - 不要忽略 M_max 限制（过多连接会降低性能）

  **Parallelization**: NO (sequential with T13) | Wave 3 | Blocks: T14, T16, T17 | Blocked By: T6, T7, T8, T15

  **Acceptance Criteria**:
  - [ ] 插入 1000 个向量后能正确搜索
  - [ ] 插入后 graph 连接数不超过 2*M
  - [ ] 层数分布符合指数衰减

  **QA Scenarios**:
  ```
  Scenario: Insert and verify graph structure
    Tool: Bash
    Preconditions: All Wave 2 components ready
    Steps:
      1. Insert 1000 random vectors (dim 128)
      2. Verify graph structure: each node has at most 2*M=32 neighbors
      3. Verify entry point is set
    Expected Result: Graph is valid HNSW structure
    Evidence: .sisyphus/evidence/task-12-insert-graph.txt

  Scenario: Insert with ef_construction variation
    Tool: Bash
    Steps:
      1. Insert same 1000 vectors with ef_construction=100 and 400
      2. Compare search recall for both
    Expected Result: Higher ef_construction → better recall (at cost of slower insert)
    Evidence: .sisyphus/evidence/task-12-ef-construction-tradeoff.txt
  ```

  **Commit**: YES (group with Wave 3) | Files: include/vdb/hnsw.h, src/hnsw_insert.cpp

- [ ] 13. **HNSW 搜索算法**

  **What to do**:
  - 在 `src/hnsw_search.cpp` 中实现搜索算法
  - 实现 `HNSWIndex::search()`:
    - `std::vector<std::pair<idx_t, float>> search(const float* query, size_t k, size_t ef_search)`
    - 从 entry point 开始，逐层搜索
    - 使用 `std::priority_queue` 实现 beam search
    - 返回 top-k 结果 (ID + 距离)
  - 实现 `set_ef_search(size_t ef)` 配置搜索宽度
  - 使用 ReadLock 保护搜索（多个搜索可以并发）
  - **TDD**: 先写测试验证搜索正确性和召回率

  **Must NOT do**:
  - 不要在搜索时阻塞其他搜索（ReadLock 允许多 reader）
  - 不要返回未排序的结果（必须按距离升序）

  **Parallelization**: NO | Wave 3 (depends on T12 graph being valid) | Blocks: T19, T20 | Blocked By: T6, T7, T8, T15

  **QA Scenarios**:
  ```
  Scenario: Search returns correct top-k
    Tool: Bash
    Preconditions: Inserted 1000 vectors (T12)
    Steps:
      1. Search with k=10, ef_search=100
      2. Compare against brute-force for recall
    Expected Result: Recall > 0.95 (for 1000 vectors)
    Evidence: .sisyphus/evidence/task-13-search-recall.txt

  Scenario: Search with varying ef_search
    Tool: Bash
    Steps:
      1. Search with ef_search=10, 50, 100, 200
      2. Measure recall vs latency for each
    Expected Result: Higher ef_search → higher recall but slower
    Evidence: .sisyphus/evidence/task-13-ef-tradeoff.txt

  Scenario: Empty index search
    Tool: Bash
    Steps:
      1. Search in empty index
    Expected Result: Returns empty result set gracefully
    Evidence: .sisyphus/evidence/task-13-empty-search.txt
  ```

  **Commit**: YES (group with Wave 3) | Files: src/hnsw_search.cpp

- [ ] 14. **HNSW 删除算法**

  **What to do**:
  - 在 `src/hnsw_remove.cpp` 中实现删除
  - 实现 `HNSWIndex::remove(idx_t id)`:
    - 标记向量为已删除 (VectorStorage 层面)
    - 断开该节点的所有图连接
    - 从该节点的邻居中移除指向它的反向连接
    - 如果删除的是 entry point，选择新的 entry point
  - 使用 WriteLock 保护（删除是写操作）
  - **TDD**: 先写测试验证删除后搜索不再返回该向量

  **Must NOT do**:
  - 不要做物理删除（V1 只做标记删除，不压缩图）
  - 不要尝试修复由于删除导致的图割裂（V1 简化处理）

  **Parallelization**: NO | Wave 3 | Blocks: T20 | Blocked By: T6, T7, T8, T12

  **Acceptance Criteria**:
  - [ ] 删除后搜索不再返回该向量（或排在最后）
  - [ ] 删除 100 个向量后，其余向量的搜索召回率不显著下降（<5% drop）

  **QA Scenarios**:
  ```
  Scenario: Remove and verify search exclusion
    Tool: Bash
    Preconditions: Index with 1000 vectors
    Steps:
      1. Remove 50 vectors (IDs 0-49)
      2. Search with these exact vectors as queries
      3. Verify deleted IDs are NOT in results
    Expected Result: Deleted vectors excluded from search results
    Evidence: .sisyphus/evidence/task-14-remove-exclusion.txt

  Scenario: Remove impact on recall
    Tool: Bash
    Steps:
      1. Insert 10000 vectors, measure baseline recall
      2. Remove 1000 random vectors
      3. Measure recall again
    Expected Result: Recall drop < 5% for remaining vectors
    Evidence: .sisyphus/evidence/task-14-remove-recall-impact.txt
  ```

  **Commit**: YES (group with Wave 3) | Files: src/hnsw_remove.cpp

- [ ] 15. **距离运行时调度集成**

  **What to do**:
  - 实现 `src/distance_dispatch.cpp`
  - 在 HNSWIndex 构造函数中自动检测 SIMD 级别并选择最优距离实现
  - 将距离计算机注入到 HNSWIndex 中（而非硬编码）
  - 实现 `struct DistanceDispatcher`:
    - `static std::unique_ptr<DistanceComputer> select(SimdLevel level, DistanceMetric metric)`
  - 集成测试: 验证在不同 SIMD 级别下搜索结果一致
  - **TDD**: 写测试验证三种 SIMD 级别（标量、AVX2、NEON）搜索 top-k 一致

  **Must NOT do**:
  - 不要在搜索热路径上做 SIMD 检测（只做一次，在构造时）
  - 不要泄露平台特定的头文件到公共 API

  **Parallelization**: NO | Wave 3 | Blocks: T12, T13 | Blocked By: T9, T10

  **QA Scenarios**:
  ```
  Scenario: All SIMD levels produce same results
    Tool: Bash
    Preconditions: T9 and T10 complete
    Steps:
      1. Build index with scalar distance, add 1000 vectors, search
      2. Build index with AVX2 distance, add same vectors, search
      3. Compare top-k results
    Expected Result: Same results (within floating point tolerance)
    Evidence: .sisyphus/evidence/task-15-simd-consistency.txt
  ```

  **Commit**: YES (group with Wave 3) | Files: src/distance_dispatch.cpp

### Wave 4: 持久化 (3 并行任务)

- [ ] 16. **序列化格式 + Save/Load**

  **What to do**:
  - 创建 `include/vdb/serialize.h` + `src/serialize.cpp`
  - 定义自定义二进制序列化格式:
    - Header: magic number (8 bytes) + version (4 bytes) + checksum
    - Config section: IndexConfig 完整序列化
    - Vector data section: 向量总数 + 每个向量的 ID + 数据
    - Graph section: 节点数 + 每个节点的 level + 邻居列表
    - WAL replay position (最后应用的 WAL 位置)
  - 实现 `Status HNSWIndex::save(const char* path)`:
    - 使用 WriteLock 保护（保存时不允许修改）
    - 写入临时文件 → 原子重命名
  - 实现 `Status HNSWIndex::load(const char* path)`:
    - 验证 magic + checksum
    - 重建 VectorStorage + HNSWGraph + Config
  - 支持大端/小端检测并统一为小端格式
  - **TDD**: 写测试验证 save → load → 搜索结果一致

  **Must NOT do**:
  - 不要使用 protobuf/flatbuffers（纯自定义二进制，减少依赖）
  - 不要在 save 路径包含用户数据以外的额外文件

  **Parallelization**: YES | Wave 4 (with T17, T18) | Blocks: T19, T20 | Blocked By: T6, T7, T12

  **Acceptance Criteria**:
  - [ ] save + load 后搜索 top-10 与之前完全一致
  - [ ] 加载损坏文件返回错误而非崩溃
  - [ ] 加载不兼容版本返回明确的错误信息

  **QA Scenarios**:
  ```
  Scenario: Save and reload consistency
    Tool: Bash
    Preconditions: Index with 1000 inserted vectors
    Steps:
      1. Search k=10, record results
      2. save("test_index.vdb")
      3. Load new index from file
      4. Search same query, compare results
    Expected Result: Results identical before and after save/load
    Evidence: .sisyphus/evidence/task-16-save-load-consistency.txt

  Scenario: Corrupted file handling
    Tool: Bash
    Steps:
      1. Save valid index
      2. Corrupt first 4 bytes
      3. Attempt load
    Expected Result: Returns Status::Corrupted error, not crash
    Evidence: .sisyphus/evidence/task-16-corrupt-handling.txt
  ```

  **Commit**: YES (group with Wave 4) | Files: include/vdb/serialize.h, src/serialize.cpp

- [ ] 17. **WAL (Write-Ahead Log)**

  **What to do**:
  - 创建 `include/vdb/wal.h` + `src/wal.cpp`
  - 定义 WAL 记录格式:
    - `enum class WalOp : uint8_t { Add, Remove, Clear }`
    - 每条记录: CRC32 (4 bytes) + timestamp (8 bytes) + op (1 byte) + id (8 bytes) + data length (4 bytes) + vector data (variable)
  - 实现 `class WriteAheadLog`:
    - `Status append_add(idx_t id, const float* vector, size_t dim)`
    - `Status append_remove(idx_t id)`
    - `Status append_clear()`
    - `Status replay(HNSWIndex* index)` — 重放所有未应用的记录
    - `Status truncate()` — 截断已应用的记录
    - `size_t get_applied_lsn()` — 最后应用的位置
  - WAL 文件: `index_name.wal`，与序列化文件同目录
  - 在 `HNSWIndex::add()` 和 `remove()` 中同步写入 WAL
  - 使用 `O_DSYNC` 或 `fdatasync` 确保持久化
  - **TDD**: 写测试验证 WAL 写入 + 重放正确

  **Must NOT do**:
  - 不要在每个操作后 fsync（批量 fsync，每 N 次或每 10ms）
  - 不要阻塞主线程等待 WAL 写入（异步写入或批量提交）

  **Parallelization**: YES | Wave 4 (with T16) | Blocks: T18 | Blocked By: T6, T12

  **Acceptance Criteria**:
  - [ ] 插入 1000 个向量后 WAL 包含 1000 条 Add 记录
  - [ ] 删除后 WAL 包含 Remove 记录
  - [ ] WAL 重放后索引状态与 crash 前一致

  **QA Scenarios**:
  ```
  Scenario: WAL records all operations
    Tool: Bash
    Preconditions: Wave 3 (HNSW with WAL enabled)
    Steps:
      1. Add 100 vectors, remove 10
      2. Check WAL file exists and contains 110 records
    Expected Result: WAL file has correct record count
    Evidence: .sisyphus/evidence/task-17-wal-records.txt

  Scenario: Crash recovery via WAL replay
    Tool: Bash
    Steps:
      1. Add 500 vectors, save index
      2. Add 100 more vectors (in WAL but not saved)
      3. Load from saved index, replay WAL
      4. Verify all 600 vectors searchable
    Expected Result: WAL replay restores all 600 vectors
    Evidence: .sisyphus/evidence/task-17-wal-recovery.txt
  ```

  **Commit**: YES (group with Wave 4) | Files: include/vdb/wal.h, src/wal.cpp

- [ ] 18. **崩溃恢复 (Recovery)**

  **What to do**:
  - 创建 `src/recovery.cpp`
  - 实现 `Status HNSWIndex::recover(const char* index_path)`:
    - 尝试 load index file
    - 如果 index file 不存在，尝试仅从 WAL 恢复
    - 读取 WAL 的最后应用位置 (LSN)
    - 从 LSN 之后开始重放 WAL 记录
    - 验证 WAL 每条记录的 CRC32 校验和
    - 如果 WAL 尾部有截断记录（crash 时写入不完整），安全跳过
  - 实现 `Status HNSWIndex::open(const char* path, bool recover_from_wal)`:
    - 自动判断：先尝试 load，如果有 WAL 则 recovery
  - 恢复完成后自动截断 WAL
  - **TDD**: 写测试模拟多种崩溃场景

  **Must NOT do**:
  - 不要在 recovery 时允许并发操作
  - 不要假设 WAL 是完全一致的（必须处理尾部截断）

  **Parallelization**: YES | Wave 4 (with T16) | Blocks: T20 | Blocked By: T16, T17

  **Acceptance Criteria**:
  - [ ] 从完整的 index + WAL 恢复后一致性
  - [ ] 从仅 WAL（无 index 文件）恢复后一致性
  - [ ] 从截断的 WAL（模拟 crash）优雅恢复

  **QA Scenarios**:
  ```
  Scenario: Full recovery from index + WAL
    Tool: Bash
    Preconditions: T16, T17 complete
    Steps:
      1. Create index, add 1000 vectors, save
      2. Add 200 more (WAL only), simulate crash (kill -9)
      3. Open with recover_from_wal=true
      4. Search verify all 1200 vectors present
    Expected Result: Clean recovery, all data intact
    Evidence: .sisyphus/evidence/task-18-full-recovery.txt

  Scenario: Recovery from WAL only (no index)
    Tool: Bash
    Steps:
      1. Create index, add 1000 vectors (WAL only, never saved)
      2. Simulate crash
      3. Recover from WAL only
    Expected Result: All 1000 vectors recovered
    Evidence: .sisyphus/evidence/task-18-wal-only-recovery.txt
  ```

  **Commit**: YES (group with Wave 4) | Files: src/recovery.cpp

### Wave 5: 集成 (4 并行任务)

- [ ] 19. **公共 C API (vdb.h)**

  **What to do**:
  - 创建 `include/vdb/vdb.h` (纯 C API):
    - `typedef struct vdb_index vdb_index_t` (不透明句柄)
    - `vdb_index_t* vdb_create(const vdb_config_t* config)`
    - `void vdb_destroy(vdb_index_t* index)`
    - `int vdb_add(vdb_index_t* idx, int64_t id, const float* vec, size_t dim)`
    - `int vdb_add_int8(vdb_index_t* idx, int64_t id, const int8_t* vec, size_t dim)`
    - `int vdb_add_binary(vdb_index_t* idx, int64_t id, const uint8_t* vec, size_t bytes)`
    - `int vdb_search(vdb_index_t* idx, const float* query, size_t k, int64_t* ids, float* distances)`
    - `int vdb_remove(vdb_index_t* idx, int64_t id)`
    - `int vdb_save(vdb_index_t* idx, const char* path)`
    - `int vdb_load(vdb_index_t** idx, const char* path)`
    - `int vdb_open(vdb_index_t** idx, const char* path, int recover)`
    - `size_t vdb_size(vdb_index_t* idx)`
    - `void vdb_set_ef_search(vdb_index_t* idx, size_t ef)`
    - `void vdb_set_ef_construction(vdb_index_t* idx, size_t ef)`
  - 定义 `vdb_config_t`:
    - `int storage_type` (0=Float32, 1=Int8, 2=Binary)
    - `int metric` (0=L2, 1=IP, 2=Cosine, 3=Hamming)
    - `size_t dimension`
    - `size_t M`
    - `size_t ef_construction`
    - `size_t ef_search`
    - `size_t max_elements`
    - `int enable_wal`
  - C++ 实现文件 `src/vdb_api.cpp`: 包装 HNSWIndex 调用
  - 所有函数返回 int: 0=成功, 负数=错误码
  - C 链接: `extern "C"` + `#ifdef __cplusplus`
  - **TDD**: 写 C API 测试（从 C 和 C++ 分别调用）

  **Must NOT do**:
  - 不要在 C API 中暴露 C++ 类型
  - 不要使用 STL 类型在 API 边界（纯 C 结构体 + 指针 + 整数）

  **Parallelization**: YES | Wave 5 (with T20, T21, T22) | Blocks: T20, T22 | Blocked By: T1, T13, T16

  **Acceptance Criteria**:
  - [ ] C API 可从纯 C 程序调用
  - [ ] 所有 API 函数返回正确错误码
  - [ ] `vdb_create` / `vdb_add` / `vdb_search` 工作流完整

  **QA Scenarios**:
  ```
  Scenario: Complete C API workflow
    Tool: Bash
    Preconditions: All previous tasks complete
    Steps:
      1. Write C test: create index → add 100 vectors → search → save → destroy
      2. Compile with gcc (not g++) to verify pure C compatibility
      3. Run and verify output
    Expected Result: Complete workflow works from pure C
    Evidence: .sisyphus/evidence/task-19-c-api-workflow.txt

  Scenario: Error codes returned correctly
    Tool: Bash
    Steps:
      1. Search on empty index
      2. Add with dim > max_dim
      3. Load non-existent file
    Expected Result: Each returns appropriate error code (< 0)
    Evidence: .sisyphus/evidence/task-19-error-codes.txt
  ```

  **Commit**: YES (group with Wave 5) | Files: include/vdb/vdb.h, src/vdb_api.cpp

- [ ] 20. **集成测试**

  **What to do**:
  - 创建 `tests/test_integration.cpp`
  - 场景 1: 完整工作流
    - create → add 10000 vectors → search with recall validation → save → load → search again
  - 场景 2: 多线程并发
    - 4 个 reader 并发搜索 + 1 个 writer 并发插入
    - 验证无数据竞争、无 crash
  - 场景 3: 持久化
    - save → load → verify results match
  - 场景 4: 删除后搜索
    - add → remove → search → verify exclusion
  - 场景 5: 混合类型
    - float32 + int8 索引的基本操作
  - 场景 6: 边界条件
    - 空索引搜索、dim=1 向量、单向量索引
  - **TDD**: 先写集成测试框架，再逐步填充场景

  **Must NOT do**:
  - 不要做压力/稳定性测试（那是基准测试的范围）
  - 不要依赖外部数据文件（所有测试数据随机生成）

  **Parallelization**: YES | Wave 5 (with T19, T21, T22) | Blocks: F1-F4 | Blocked By: T13, T14, T16, T18

  **Acceptance Criteria**:
  - [ ] 所有 6 个集成场景通过
  - [ ] 多线程测试无 TSAN 警告运行通过

  **QA Scenarios**:
  ```
  Scenario: Full workflow integration
    Tool: Bash
    Steps:
      1. Run test_integration
      2. Parse output for PASS/FAIL for each scenario
    Expected Result: All scenarios pass
    Evidence: .sisyphus/evidence/task-20-integration-pass.txt
  ```

  **Commit**: YES (group with Wave 5) | Files: tests/test_integration.cpp

- [ ] 21. **性能基准测试**

  **What to do**:
  - 创建 `benchmarks/bench_hnsw.cpp`
  - 使用 Google Benchmark 框架
  - 基准场景:
    - **插入吞吐量**: 每秒插入的向量数 (不同 batch size)
    - **搜索延迟**: p50/p95/p99 延迟 (不同 ef_search: 50/100/200)
    - **召回率基准**: 不同 ef_search 下的 recall@10
    - **多线程搜索**: 1/2/4/8 thread 下的吞吐量
    - **SIMD 对比**: 标量 vs AVX2 vs AVX-512 vs NEON
    - **内存使用**: 每百万向量的内存消耗
  - 结果输出为 CSV 格式以便分析
  - 使用 `DoNotOptimize` 和 `ClobberMemory` 防止优化
  - **TDD**: 先写基准框架，验证可运行

  **Must NOT do**:
  - 不要在 CI 中运行完整基准（仅 smoke bench）
  - 不要以优化的方式运行 `--benchmark_min_time=0`（至少 0.1s）

  **Parallelization**: YES | Wave 5 (with T19, T20, T22) | Blocks: None (独立) | Blocked By: T3, T12, T13, T14

  **QA Scenarios**:
  ```
  Scenario: Benchmarks run without crash
    Tool: Bash
    Preconditions: T12, T13, T14 complete
    Steps:
      1. cmake --build build -j$(nproc)
      2. ./build/benchmarks/bench_vdb --benchmark_min_time=0.1 --benchmark_filter="Search"
    Expected Result: Benchmarks run to completion, output metrics
    Evidence: .sisyphus/evidence/task-21-bench-run.txt
  ```

  **Commit**: YES (group with Wave 5) | Files: benchmarks/bench_hnsw.cpp

- [ ] 22. **文档 + 示例**

  **What to do**:
  - 创建 `examples/basic_usage.cpp`:
    - 演示完整 C API 使用流程
    - 包括错误处理
    - 可作为用户入门代码
  - 完善 `README.md`:
    - 项目简介 + 架构概述
    - 构建说明 (CMake)
    - API 文档链接
    - 性能数据
    - 依赖说明
  - 创建 `examples/CMakeLists.txt`:
    - 编译示例程序并链接 libvdb
  - 可选: Doxygen 配置文件 + 基本注释
  - **不需要**: 完整的 API 参考文档（代码即文档）

  **Must NOT do**:
  - 不要写教程级别的文档（面向有经验的 C/C++ 工程师）
  - 不要包含任何非公开的示例数据

  **Parallelization**: YES | Wave 5 (with T19, T20, T21) | Blocks: None (独立) | Blocked By: T19

  **QA Scenarios**:
  ```
  Scenario: Example compiles and runs
    Tool: Bash
    Preconditions: T19 (C API) complete
    Steps:
      1. cmake --build build -j$(nproc)
      2. ./build/examples/basic_usage
    Expected Result: Example outputs correct search results
    Evidence: .sisyphus/evidence/task-22-example-run.txt
  ```

  **Commit**: YES (group with Wave 5) | Files: examples/basic_usage.cpp, examples/CMakeLists.txt, README.md

---

## Final Verification Wave (MANDATORY — after ALL implementation tasks)

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (compile and run tests). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check evidence files exist in .sisyphus/evidence/. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-high`
  Run `cmake --build .` + `ctest`. Review all changed files for: `as any`/`@ts-ignore` (not applicable for C++ — instead check `static_cast`/`reinterpret_cast` safety), empty catches, commented-out code, unused includes. Check AI slop: excessive comments, over-abstraction, generic names.
  Output: `Build [PASS/FAIL] | Tests [N pass/N fail] | Files [N clean/N issues] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high`
  Start from clean build. Execute EVERY QA scenario from EVERY task — follow exact steps, capture evidence. Test cross-task integration. Save to `.sisyphus/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Detect cross-task contamination.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`

---

## Commit Strategy

- **1-5** (Wave 1): `feat(infra): project scaffold and build system`
- **6-11** (Wave 2): `feat(core): vector storage, HNSW graph, and SIMD distance`
- **12-15** (Wave 3): `feat(hnsw): insert, search, remove algorithms`
- **16-18** (Wave 4): `feat(persist): serialization, WAL, and recovery`
- **19-22** (Wave 5): `feat(api): public C API, tests, benchmarks, docs`
- **F1-F4**: No commit (verification only)
- Final: `feat(vdb): v1.0.0 release`

---

## Success Criteria

### Verification Commands
```bash
mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && cmake --build . -j$(nproc)
ctest --output-on-failure
examples/basic_usage  # verify example output
```

### Final Checklist
- [ ] All 22 implementation tasks complete
- [ ] All 4 verification tasks passed
- [ ] Library builds as both `.so` and `.a`
- [ ] All tests pass (unit + integration)
- [ ] Benchmarks runnable
- [ ] Example program compiles and runs
