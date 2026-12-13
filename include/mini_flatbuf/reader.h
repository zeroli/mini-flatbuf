#pragma once

#include "mini_flatbuf/wire.h"

#include <limits>
#include <optional>
#include <string_view>

namespace mini_flatbuf {

class Table;

class Reader {
 public:
  Reader(const std::uint8_t* data, std::size_t size) : data_(data), size_(size) {
    if (!data && size) throw std::invalid_argument("null buffer");
  }
  Table root(std::string_view identifier = {}) const;

 private:
  friend class Table;
  void require(std::size_t pos, std::size_t length) const {
    if (!in_bounds(size_, pos, length)) throw std::runtime_error("truncated buffer");
  }
  template <typename T> T scalar(std::size_t pos) const {
    require(pos, sizeof(T));
    return read_scalar<T>(data_ + pos);
  }
  std::size_t indirect(std::size_t pos) const {
    const auto offset = scalar<uoffset_t>(pos);
    if (!offset || offset > size_ - pos) throw std::runtime_error("invalid relative offset");
    const auto target = pos + offset;
    require(target, 1);
    return target;
  }
  const std::uint8_t* data_;
  std::size_t size_;
};

template <typename T>
class ScalarVector {
 public:
  std::size_t size() const { return count_; }
  T at(std::size_t index) const {
    if (index >= count_) throw std::out_of_range("vector index");
    return read_scalar<T>(data_ + index * sizeof(T));
  }
 private:
  friend class Table;
  ScalarVector(const std::uint8_t* data, std::size_t count) : data_(data), count_(count) {}
  const std::uint8_t* data_;
  std::size_t count_;
};

class Table {
 public:
  template <typename T>
  T scalar(std::size_t field, T default_value = T{}) const {
    static_assert(is_wire_scalar<T>, "unsupported wire scalar");
    const auto pos = field_position(field, sizeof(T));
    return pos ? reader_.scalar<T>(*pos) : default_value;
  }

  std::optional<std::string_view> string(std::size_t field) const {
    const auto pos = offset_field(field);
    if (!pos) return std::nullopt;
    const auto length = reader_.scalar<uoffset_t>(*pos);
    const auto begin = *pos + sizeof(uoffset_t);
    reader_.require(begin, static_cast<std::size_t>(length));
    reader_.require(begin + length, 1);
    if (reader_.data_[begin + length] != 0) throw std::runtime_error("unterminated string");
    return std::string_view(reinterpret_cast<const char*>(reader_.data_ + begin), length);
  }

  template <typename T>
  std::optional<ScalarVector<T>> vector(std::size_t field) const {
    static_assert(is_wire_scalar<T>, "unsupported vector element");
    const auto pos = offset_field(field);
    if (!pos) return std::nullopt;
    const auto count = reader_.scalar<uoffset_t>(*pos);
    const auto begin = *pos + sizeof(uoffset_t);
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(T))
      throw std::runtime_error("vector length overflow");
    reader_.require(begin, static_cast<std::size_t>(count) * sizeof(T));
    return ScalarVector<T>(reader_.data_ + begin, count);
  }

  std::optional<Table> table(std::size_t field) const {
    const auto pos = offset_field(field);
    if (!pos) return std::nullopt;
    return Table(reader_, *pos);
  }

 private:
  friend class Reader;
  Table(Reader reader, std::size_t pos) : reader_(reader), pos_(pos) {
    const auto displacement = reader_.scalar<soffset_t>(pos_);
    const auto vtable = static_cast<std::int64_t>(pos_) - displacement;
    if (vtable < 0 || static_cast<std::uint64_t>(vtable) > reader_.size_)
      throw std::runtime_error("invalid vtable offset");
    vtable_ = static_cast<std::size_t>(vtable);
    vtable_size_ = reader_.scalar<voffset_t>(vtable_);
    object_size_ = reader_.scalar<voffset_t>(vtable_ + 2);
    if (vtable_size_ < 4 || vtable_size_ % 2 || object_size_ < 4)
      throw std::runtime_error("invalid table header");
    reader_.require(vtable_, vtable_size_);
    reader_.require(pos_, object_size_);
  }
  std::optional<std::size_t> field_position(std::size_t field, std::size_t width) const {
    if (field >= (vtable_size_ - 4) / 2) return std::nullopt;
    const auto offset = reader_.scalar<voffset_t>(vtable_ + 4 + field * 2);
    if (!offset) return std::nullopt;
    if (offset < sizeof(soffset_t) || !in_bounds(object_size_, offset, width))
      throw std::runtime_error("invalid table field");
    return pos_ + offset;
  }
  std::optional<std::size_t> offset_field(std::size_t field) const {
    const auto pos = field_position(field, sizeof(uoffset_t));
    return pos ? std::optional<std::size_t>(reader_.indirect(*pos)) : std::nullopt;
  }
  Reader reader_;
  std::size_t pos_;
  std::size_t vtable_ = 0;
  voffset_t vtable_size_ = 0;
  voffset_t object_size_ = 0;
};

inline Table Reader::root(std::string_view identifier) const {
  if (!identifier.empty()) {
    if (identifier.size() != 4) throw std::invalid_argument("identifier must contain four bytes");
    require(4, 4);
    if (std::string_view(reinterpret_cast<const char*>(data_ + 4), 4) != identifier)
      throw std::runtime_error("file identifier mismatch");
  }
  return Table(*this, indirect(0));
}

}  // namespace mini_flatbuf
