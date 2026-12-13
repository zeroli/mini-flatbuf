# mini-flatbuf

一个使用 C++17 实现的 FlatBuffers 教学项目，目标是在明确列出的子集内兼容 Google FlatBuffers 的二进制格式。

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

架构、阶段和支持范围见 [设计计划](docs/00-plan.md)。每个阶段的实现和限制见 `docs/` 中对应的文档。

教学示例见 [example.fbs](tests/example.fbs) 和 [端到端测试](tests/test_generated.cpp)；支持的模式语法和限制见 [模式编译器](docs/04-schema-compiler.md)。例如：

```powershell
.\build\mini_flatc.exe tests\example.fbs build\example_generated.h
```

可选的官方实现双向互操作测试见 [互操作测试](docs/05-interoperability.md)。
