#include "mini_flatbuf/wire.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <limits>

using namespace mini_flatbuf;

int main() {
  std::array<std::uint8_t, 16> data{};
  write_scalar<std::uint32_t>(data.data() + 1, 0x12345678);
  assert(data[1] == 0x78 && data[2] == 0x56 && data[3] == 0x34 && data[4] == 0x12);
  assert(read_scalar<std::uint32_t>(data.data() + 1) == 0x12345678);
  write_scalar<std::int64_t>(data.data(), std::numeric_limits<std::int64_t>::min());
  assert(read_scalar<std::int64_t>(data.data()) == std::numeric_limits<std::int64_t>::min());
  write_scalar<float>(data.data(), 1.5f);
  assert(data[0] == 0 && data[1] == 0 && data[2] == 0xc0 && data[3] == 0x3f);
  assert(read_scalar<float>(data.data()) == 1.5f);
  write_scalar<double>(data.data() + 1, -3.25);
  assert(read_scalar<double>(data.data() + 1) == -3.25);
  assert(in_bounds(8, 8, 0));
  assert(!in_bounds(8, 9, 0));
  assert(!in_bounds(8, 7, std::numeric_limits<std::size_t>::max()));
}
