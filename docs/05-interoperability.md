# 阶段 5：官方实现互操作

除了手工推导的固定字节样本，增加可选的官方 FlatBuffers 互操作测试：官方 verifier 和读取器验证本项目构建的数据；本项目读取器读取官方构建的数据，包括复用 vtable 的子表。

此测试不把官方代码作为项目依赖或复制到仓库。准备官方 `flatc` 和对应版本头文件后，在配置时指定：

```powershell
cmake -S . -B build -G Ninja `
  -DMINI_FLATBUF_REFERENCE_FLATC=C:\path\to\flatc.exe `
  -DMINI_FLATBUF_REFERENCE_INCLUDE=C:\path\to\flatbuffers\include
cmake --build build
ctest --test-dir build --output-on-failure
```

开发时使用 Google FlatBuffers v25.2.10 测试。测试只证明列出的模式及数据类型互通，不能代表所有官方功能均受支持。
