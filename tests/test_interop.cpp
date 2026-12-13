#include "example_generated.h"
#include "mini_flatbuf/builder.h"
#include "mini_flatbuf/reader.h"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
  mini_flatbuf::Builder mini;
  auto name = mini.create_string("Dragon");
  auto scores = mini.create_vector<std::uint64_t>({12, 34});
  mini.start_table(1);
  mini.add_scalar<std::int16_t>(0, 15);
  auto weapon = mini.end_table();
  mini.start_table(4);
  mini.add_offset(3, weapon);
  mini.add_offset(2, scores);
  mini.add_offset(1, name);
  mini.add_scalar<std::int32_t>(0, 100);
  auto bytes = mini.finish(mini.end_table(), "MONS");
  flatbuffers::Verifier verifier(bytes.data(), bytes.size());
  assert(VerifyMonsterBuffer(verifier));
  auto official = GetMonster(bytes.data());
  assert(official->hp() == 100);
  assert(official->name()->str() == "Dragon");
  assert(official->scores()->Get(1) == 34);
  assert(official->weapon()->damage() == 15);

  flatbuffers::FlatBufferBuilder reference;
  auto official_name = reference.CreateString("Hydra");
  auto official_scores = reference.CreateVector(std::vector<std::uint64_t>{56, 78});
  auto first_weapon = CreateWeapon(reference, 10);
  (void)first_weapon;
  auto second_weapon = CreateWeapon(reference, 11);
  (void)second_weapon;
  auto third_weapon = CreateWeapon(reference, 20);
  auto root = CreateMonster(reference, 200, official_name, official_scores, third_weapon);
  FinishMonsterBuffer(reference, root);
  const auto* official_weapon = reinterpret_cast<const std::uint8_t*>(
      GetMonster(reference.GetBufferPointer())->weapon());
  assert(mini_flatbuf::read_scalar<mini_flatbuf::soffset_t>(official_weapon) < 0);
  auto table = mini_flatbuf::Reader(reference.GetBufferPointer(), reference.GetSize()).root("MONS");
  assert(table.scalar<std::int32_t>(0) == 200);
  assert(table.string(1).value() == "Hydra");
  assert(table.vector<std::uint64_t>(2)->at(1) == 78);
  assert(table.table(3)->scalar<std::int16_t>(0) == 20);
}
