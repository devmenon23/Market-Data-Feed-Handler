#include "wire_format/big_endian.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

namespace wire_format {
namespace {

TEST(BigEndianTest, ReadsUint16MostSignificantByteFirst) {
  const std::array encoded{std::byte{0xFE}, std::byte{0x01}};
  EXPECT_EQ(read_big_endian_uint16(encoded.data()), 0xFE01);
}

TEST(BigEndianTest, ReadsUint48WithoutTouchingNeighbouringBytes) {
  // 16:00:00 as nanoseconds since midnight: the width of an ITCH timestamp.
  const std::array encoded{std::byte{0xFF}, std::byte{0x34}, std::byte{0x63}, std::byte{0x0B},
                           std::byte{0x8A}, std::byte{0x00}, std::byte{0x00}, std::byte{0xFF}};
  EXPECT_EQ(read_big_endian_uint48(encoded.data() + 1), 57'600'000'000'000U);
}

TEST(BigEndianTest, ReadsUint64MostSignificantByteFirst) {
  const std::array encoded{std::byte{0xFE}, std::byte{0xDC}, std::byte{0xBA}, std::byte{0x98},
                           std::byte{0x76}, std::byte{0x54}, std::byte{0x32}, std::byte{0x10}};
  EXPECT_EQ(read_big_endian_uint64(encoded.data()), 0xFEDC'BA98'7654'3210U);
}

TEST(BigEndianTest, WritesUint16MostSignificantByteFirst) {
  std::array<std::byte, 2> encoded{};
  write_big_endian_uint16(encoded.data(), 0xFE01);
  EXPECT_EQ(encoded, (std::array{std::byte{0xFE}, std::byte{0x01}}));
}

TEST(BigEndianTest, WritesUint48WithoutTouchingNeighbouringBytes) {
  std::array<std::byte, 8> encoded{};
  encoded.fill(std::byte{0xFF});
  write_big_endian_uint48(encoded.data() + 1, 57'600'000'000'000U);
  EXPECT_EQ(encoded, (std::array{std::byte{0xFF}, std::byte{0x34}, std::byte{0x63}, std::byte{0x0B},
                                 std::byte{0x8A}, std::byte{0x00}, std::byte{0x00}, std::byte{0xFF}}));
}

TEST(BigEndianTest, WritesUint64MostSignificantByteFirst) {
  std::array<std::byte, 8> encoded{};
  write_big_endian_uint64(encoded.data(), 0xFEDC'BA98'7654'3210U);
  EXPECT_EQ(encoded, (std::array{std::byte{0xFE}, std::byte{0xDC}, std::byte{0xBA}, std::byte{0x98},
                                 std::byte{0x76}, std::byte{0x54}, std::byte{0x32}, std::byte{0x10}}));
}

}  // namespace
}  // namespace wire_format
