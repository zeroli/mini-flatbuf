#pragma once

#include "mini_flatbuf/wire.h"

#include <algorithm>
#include <array>
#include <limits>
#include <string>
#include <vector>

namespace mini_flatbuf {

class Builder {
 public:
  using Offset = uoffset_t;

  Offset create_string(const std::string& value) {
    require_idle();
    check_length(value.size(), 1);
    prep(4, value.size() + 1);
    bytes_.push_back(0);
    for (auto it = value.rbegin(); it != value.rend(); ++it) {
      bytes_.push_back(static_cast<std::uint8_t>(*it));
    }
    push_scalar(static_cast<uoffset_t>(value.size()));
    return size();
  }

  template <typename T>
  Offset create_vector(const std::vector<T>& values) {
    static_assert(is_wire_scalar<T>, "vector elements must be wire scalars");
    require_idle();
    if (values.size() > max_size() / sizeof(T)) throw std::length_error("vector too large");
    const std::size_t length = values.size() * sizeof(T);
    check_length(length, 0);
    prep(4, length);
    prep(sizeof(T), length);
    for (auto it = values.rbegin(); it != values.rend(); ++it) push_scalar<T>(*it);
    push_scalar(static_cast<uoffset_t>(values.size()));
    return size();
  }

  void start_table(std::size_t field_count) {
    require_idle();
    if (field_count > (std::numeric_limits<voffset_t>::max() - 4) / 2)
      throw std::length_error("too many fields");
    fields_.assign(field_count, 0);
    table_start_ = size();
    nested_ = true;
  }

  template <typename T>
  void add_scalar(std::size_t field, T value, T default_value = T{}) {
    check_field(field);
    if (value == default_value) return;
    push_scalar(value);
    fields_[field] = size();
  }

  void add_offset(std::size_t field, Offset target) {
    check_field(field);
    if (target == 0) return;
    push_offset(target);
    fields_[field] = size();
  }

  Offset end_table() {
    if (!nested_) throw std::logic_error("no table is open");
    push_scalar<soffset_t>(0);
    const Offset object = size();
    const std::size_t object_size = object - table_start_;
    if (object_size > std::numeric_limits<voffset_t>::max())
      throw std::length_error("table too large");
    std::size_t count = fields_.size();
    while (count && fields_[count - 1] == 0) --count;
    for (std::size_t i = count; i > 0; --i) {
      const auto loc = fields_[i - 1];
      push_scalar<voffset_t>(loc ? static_cast<voffset_t>(object - loc) : 0);
    }
    push_scalar<voffset_t>(static_cast<voffset_t>(object_size));
    push_scalar<voffset_t>(static_cast<voffset_t>(4 + count * 2));
    const Offset vtable = size();
    if (vtable - object > static_cast<Offset>(std::numeric_limits<soffset_t>::max()))
      throw std::length_error("vtable too far from table");
    patch_scalar<soffset_t>(object, static_cast<soffset_t>(vtable - object));
    nested_ = false;
    fields_.clear();
    return object;
  }

  std::vector<std::uint8_t> finish(Offset root, const std::string& identifier = {}) {
    require_idle();
    if (finished_) throw std::logic_error("builder already finished");
    if (!root || root > size()) throw std::invalid_argument("invalid root offset");
    if (!identifier.empty() && identifier.size() != 4)
      throw std::invalid_argument("file identifier must contain four bytes");
    prep(max_align_, 4 + identifier.size());
    for (auto it = identifier.rbegin(); it != identifier.rend(); ++it)
      bytes_.push_back(static_cast<std::uint8_t>(*it));
    push_offset(root);
    finished_ = true;
    return std::vector<std::uint8_t>(bytes_.rbegin(), bytes_.rend());
  }

 private:
  static constexpr std::size_t max_size() {
    return static_cast<std::size_t>(std::numeric_limits<soffset_t>::max());
  }
  Offset size() const { return static_cast<Offset>(bytes_.size()); }
  void check_length(std::size_t length, std::size_t extra) const {
    if (length > max_size() - extra || bytes_.size() > max_size() - length - extra)
      throw std::length_error("buffer too large");
  }
  void require_idle() const {
    if (nested_) throw std::logic_error("table is open");
    if (finished_) throw std::logic_error("builder already finished");
  }
  void check_field(std::size_t field) const {
    if (!nested_ || field >= fields_.size()) throw std::out_of_range("invalid table field");
    if (fields_[field]) throw std::logic_error("field already written");
  }
  void prep(std::size_t alignment, std::size_t additional) {
    max_align_ = std::max(max_align_, alignment);
    check_length(additional, alignment - 1);
    const std::size_t padding = (0 - (bytes_.size() + additional)) & (alignment - 1);
    bytes_.insert(bytes_.end(), padding, 0);
  }
  template <typename T>
  void push_scalar(T value) {
    prep(sizeof(T), 0);
    check_length(sizeof(T), 0);
    std::array<std::uint8_t, sizeof(T)> data{};
    write_scalar<T>(data.data(), value);
    bytes_.insert(bytes_.end(), data.rbegin(), data.rend());
  }
  void push_offset(Offset target) {
    if (!target || target > size()) throw std::invalid_argument("invalid object offset");
    prep(4, 0);
    check_length(4, 0);
    push_scalar<uoffset_t>(size() + 4 - target);
  }
  template <typename T>
  void patch_scalar(Offset location, T value) {
    std::array<std::uint8_t, sizeof(T)> data{};
    write_scalar<T>(data.data(), value);
    for (std::size_t i = 0; i < sizeof(T); ++i) bytes_[location - i - 1] = data[i];
  }
  std::vector<std::uint8_t> bytes_;
  std::vector<Offset> fields_;
  Offset table_start_ = 0;
  std::size_t max_align_ = 1;
  bool nested_ = false;
  bool finished_ = false;
};

}  // namespace mini_flatbuf
