#include "mini_flatbuf/builder.h"
#include "mini_flatbuf/reader.h"

#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace mini_flatbuf;

template <typename F> void fails(F f) {
  bool threw = false;
  try { f(); } catch (const std::runtime_error&) { threw = true; }
  assert(threw);
}

int main() {
  Builder b;
  auto str = b.create_string(std::string("a\0b", 3));
  auto vec = b.create_vector<std::int16_t>({-1, 42});
  b.start_table(4);
  b.add_offset(1, str);
  b.add_offset(2, vec);
  b.add_scalar<std::int32_t>(0, 7);
  auto bytes = b.finish(b.end_table(), "TEST");
  auto root = Reader(bytes.data(), bytes.size()).root("TEST");
  assert(root.scalar<std::int32_t>(0) == 7);
  assert(root.scalar<std::int32_t>(3, 99) == 99);
  assert(root.string(1).value() == std::string_view("a\0b", 3));
  auto values = root.vector<std::int16_t>(2).value();
  assert(values.size() == 2 && values.at(0) == -1 && values.at(1) == 42);
  fails([&] { Reader(bytes.data(), bytes.size()).root("NOPE"); });
  for (std::size_t size = 0; size < bytes.size(); ++size) {
    fails([&] {
      auto table = Reader(bytes.data(), size).root("TEST");
      table.scalar<std::int32_t>(0);
      table.string(1);
      table.vector<std::int16_t>(2);
    });
  }
  const std::vector<std::uint8_t> negative_vtable = {
      4, 0, 0, 0, 0xf8, 0xff, 0xff, 0xff, 7, 0, 0, 0,
      6, 0, 8, 0, 4, 0};
  assert(Reader(negative_vtable.data(), negative_vtable.size()).root()
             .scalar<std::int32_t>(0) == 7);
  auto corrupt = bytes;
  write_scalar<uoffset_t>(corrupt.data(), 0xffffffffu);
  fails([&] { Reader(corrupt.data(), corrupt.size()).root(); });
  corrupt = bytes;
  const auto table_pos = read_scalar<uoffset_t>(corrupt.data());
  write_scalar<soffset_t>(corrupt.data() + table_pos, 0x7fffffff);
  fails([&] { Reader(corrupt.data(), corrupt.size()).root(); });

  corrupt = bytes;
  const auto vtable_pos = table_pos - read_scalar<soffset_t>(corrupt.data() + table_pos);
  const auto string_field = table_pos + read_scalar<voffset_t>(corrupt.data() + vtable_pos + 6);
  const auto string_pos = string_field + read_scalar<uoffset_t>(corrupt.data() + string_field);
  corrupt[string_pos + 4 + 3] = 1;
  fails([&] { Reader(corrupt.data(), corrupt.size()).root().string(1); });
  write_scalar<uoffset_t>(corrupt.data() + string_pos, 0xffffffffu);
  fails([&] { Reader(corrupt.data(), corrupt.size()).root().string(1); });

  corrupt = bytes;
  const auto vector_field = table_pos + read_scalar<voffset_t>(corrupt.data() + vtable_pos + 8);
  const auto vector_pos = vector_field + read_scalar<uoffset_t>(corrupt.data() + vector_field);
  write_scalar<uoffset_t>(corrupt.data() + vector_pos, 0xffffffffu);
  fails([&] { Reader(corrupt.data(), corrupt.size()).root().vector<std::int16_t>(2); });
}
