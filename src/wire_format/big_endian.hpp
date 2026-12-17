#pragma once

#include <cstddef>
#include <cstdint>

// Big-endian integers as ITCH 5.0 and MoldUDP64 put them on the wire. Each
// function touches exactly as many bytes as its name says, at any alignment.
// The caller guarantees that those bytes are in bounds.
namespace wire_format {

namespace detail {

template <std::size_t byte_count>
[[nodiscard]] constexpr std::uint64_t read_big_endian_bytes(const std::byte* source) noexcept {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < byte_count; ++i) {
    value = (value << 8) | std::to_integer<std::uint64_t>(source[i]);
  }
  return value;
}

template <std::size_t byte_count>
constexpr void write_big_endian_bytes(std::byte* destination, std::uint64_t value) noexcept {
  for (std::size_t i = byte_count; i > 0; --i) {
    destination[i - 1] = static_cast<std::byte>(value & 0xFF);
    value >>= 8;
  }
}

}  // namespace detail

[[nodiscard]] constexpr std::uint16_t read_big_endian_uint16(const std::byte* source) noexcept {
  return static_cast<std::uint16_t>(detail::read_big_endian_bytes<2>(source));
}

[[nodiscard]] constexpr std::uint64_t read_big_endian_uint48(const std::byte* source) noexcept {
  return detail::read_big_endian_bytes<6>(source);
}

[[nodiscard]] constexpr std::uint64_t read_big_endian_uint64(const std::byte* source) noexcept {
  return detail::read_big_endian_bytes<8>(source);
}

constexpr void write_big_endian_uint16(std::byte* destination, std::uint16_t value) noexcept {
  detail::write_big_endian_bytes<2>(destination, value);
}

// The value must fit in 48 bits; higher bits are dropped.
constexpr void write_big_endian_uint48(std::byte* destination, std::uint64_t value) noexcept {
  detail::write_big_endian_bytes<6>(destination, value);
}

constexpr void write_big_endian_uint64(std::byte* destination, std::uint64_t value) noexcept {
  detail::write_big_endian_bytes<8>(destination, value);
}

}  // namespace wire_format
