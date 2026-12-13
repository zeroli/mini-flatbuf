#include "example_generated.h"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
  mini_flatbuf::Builder builder;
  auto name = builder.create_string("Dragon");
  auto scores = builder.create_vector<std::uint64_t>({12, 34});
  auto weapon = Weapon::create(builder, 15);
  auto monster = Monster::create(builder, 100, name, scores, weapon);
  auto bytes = builder.finish(monster, "MONS");
  auto result = get_root(mini_flatbuf::Reader(bytes.data(), bytes.size()));
  assert(result.hp() == 100);
  assert(result.name().value() == "Dragon");
  assert(result.scores()->at(1) == 34);
  assert(result.weapon()->damage() == 15);

  mini_flatbuf::Builder defaults;
  auto empty = Monster::create(defaults, 0, 0, 0, 0);
  auto default_bytes = defaults.finish(empty, "MONS");
  auto default_result = get_root(mini_flatbuf::Reader(default_bytes.data(), default_bytes.size()));
  assert(default_result.hp() == 0);
  assert(!default_result.name() && !default_result.scores() && !default_result.weapon());
}
