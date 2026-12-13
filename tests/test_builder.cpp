#include "mini_flatbuf/builder.h"

#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace mini_flatbuf;

int main() {
  Builder b;
  auto text = b.create_string("A");
  b.start_table(2);
  b.add_offset(1, text);
  b.add_scalar<std::int32_t>(0, 7);
  auto root = b.end_table();
  const std::vector<std::uint8_t> expected = {
      12, 0, 0, 0, 8, 0, 12, 0, 4, 0, 8, 0,
      8, 0, 0, 0, 7, 0, 0, 0, 4, 0, 0, 0,
      1, 0, 0, 0, 'A', 0, 0, 0};
  assert(b.finish(root) == expected);

  Builder vectors;
  auto vec = vectors.create_vector<std::uint64_t>({11, 22});
  vectors.start_table(1);
  vectors.add_offset(0, vec);
  auto data = vectors.finish(vectors.end_table(), "TEST");
  assert(data[4] == 'T' && data[7] == 'T');
  auto table = read_scalar<uoffset_t>(data.data());
  auto vt = table - read_scalar<soffset_t>(data.data() + table);
  auto field = table + read_scalar<voffset_t>(data.data() + vt + 4);
  auto vector_pos = field + read_scalar<uoffset_t>(data.data() + field);
  assert(read_scalar<uoffset_t>(data.data() + vector_pos) == 2);
  assert((vector_pos + 4) % 8 == 0);
  assert(read_scalar<std::uint64_t>(data.data() + vector_pos + 4) == 11);
  assert(read_scalar<std::uint64_t>(data.data() + vector_pos + 12) == 22);

  bool threw = false;
  try { b.create_string("late"); } catch (const std::logic_error&) { threw = true; }
  assert(threw);
  Builder invalid;
  invalid.start_table(1);
  threw = false;
  try { invalid.add_offset(0, 999); } catch (const std::invalid_argument&) { threw = true; }
  assert(threw);
}
