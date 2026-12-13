# 阶段 4：模式编译器

`mini_flatc 输入.fbs 输出.h` 通过词法分析、语法分析和类型检查生成 C++17 头文件。生成的类提供零拷贝读取接口和 `create` 构建函数；引用字段传入提前构建的偏移，零表示缺失。根对象使用 `get_root` 读取，构建时需将模式声明的文件标识符传给 `finish`。

支持 `table`、`root_type`、可选 `file_identifier`、`//` 注释；字段支持 `byte`、`ubyte`、`short`、`ushort`、`int`、`uint`、`long`、`ulong`、`float`、`double`、`string`、表引用及这些数值类型的向量。数值默认值固定为零。根类型必须声明。字段顺序决定 vtable 中的字段编号。

不支持 namespace、include、显式默认值、bool、enum、struct、union、属性、字符串或表向量、JSON、反射及官方生成器的全部语法；遇到不支持的语法应报错。生成头文件放在全局命名空间，当前同一翻译单元只支持包含一个生成头文件。测试在构建时生成并编译头文件，覆盖子表、缺省字段和错误模式。

为保证生成的是合法 C++，不接受 C++ 关键字或与生成代码冲突的标识符，包括与任何表类型同名的字段及 `create`、`table_`、`builder` 字段名。
