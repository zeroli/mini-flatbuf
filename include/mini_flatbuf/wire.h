#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <type_traits>

namespace mini_flatbuf {

using uoffset_t = std::uint32_t;
using soffset_t = std::int32_t;
using voffset_t = std::uint16_t;

template <typename T>
constexpr bool is_wire_scalar =
    (std::is_integral<T>::value && !std::is_same<T, bool>::value) ||
    std::is_same<T, float>::value || std::is_same<T, double>::value;

template <typename T>
T read_scalar(const std::uint8_t* data) {
  static_assert(is_wire_scalar<T>, "unsupported wire scalar");
  static_assert(sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 || sizeof(T) == 8,
                "unsupported scalar width");
  std::uint64_t bits = 0;
  for (std::size_t i = 0; i < sizeof(T); ++i) {
    bits |= static_cast<std::uint64_t>(data[i]) << (8 * i);
  }
  if constexpr (std::is_floating_point<T>::value) {
    if constexpr (sizeof(T) == 4) {
      const auto raw = static_cast<std::uint32_t>(bits);
      T value;
      std::memcpy(&value, &raw, sizeof value);
      return value;
    } else {
      T value;
      std::memcpy(&value, &bits, sizeof value);
      return value;
    }
  } else {
    using U = typename std::make_unsigned<T>::type;
    const U raw = static_cast<U>(bits);
    T value;
    std::memcpy(&value, &raw, sizeof value);
    return value;
  }
}

template <typename T>
void write_scalar(std::uint8_t* data, T value) {
  static_assert(is_wire_scalar<T>, "unsupported wire scalar");
  static_assert(sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 || sizeof(T) == 8,
                "unsupported scalar width");
  std::uint64_t bits = 0;
  if constexpr (std::is_floating_point<T>::value) {
    if constexpr (sizeof(T) == 4) {
      std::uint32_t raw;
      std::memcpy(&raw, &value, sizeof raw);
      bits = raw;
    } else {
      std::memcpy(&bits, &value, sizeof bits);
    }
  } else {
    using U = typename std::make_unsigned<T>::type;
    U raw;
    std::memcpy(&raw, &value, sizeof raw);
    bits = raw;
  }
  for (std::size_t i = 0; i < sizeof(T); ++i) {
    data[i] = static_cast<std::uint8_t>(bits >> (8 * i));
  }
}

inline bool in_bounds(std::size_t size, std::size_t pos, std::size_t length) {
  return pos <= size && length <= size - pos;
}

}  // namespace mini_flatbuf
