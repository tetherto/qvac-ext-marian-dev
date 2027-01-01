#include "catch.hpp"
#include "common/binary.h"
#include "common/binary_intgemm.h"

#include <cstdio>
#include <cstring>

TEST_CASE("binary loader checks intgemm payloads before converting them", "[binary]") {
  using namespace marian;
  const std::string path = "test-intgemm-loader.bin";
  struct Cleanup {
    const std::string& path;
    ~Cleanup() { std::remove(path.c_str()); }
  } cleanup{path};

  io::Item item;
  item.shape = Shape{64, 8};
  item.type = Type::intgemm8;
  for(const char* name : {"weights", "Wemb000"}) {
    item.name = name;
    item.bytes.assign(256, 0);
    io::binary::saveItems(path, {item});
    std::vector<io::Item> loaded;
    REQUIRE_THROWS_AS(io::binary::loadItems(path, loaded), std::runtime_error);
  }

  // A full embedding contains 512 quantized values, a multiplier and padding.
  item.name = "Wemb000";
  item.bytes.assign(768, 0);
  item.bytes[0] = 3;
  const float multiplier = 2.0f;
  std::memcpy(item.bytes.data() + 512, &multiplier, sizeof(multiplier));
  io::binary::saveItems(path, {item});
  std::vector<io::Item> loaded;
  io::binary::loadItems(path, loaded);
  REQUIRE(loaded.size() == 1);
  REQUIRE(loaded.front().type == Type::float32);
  REQUIRE(loaded.front().bytes.size() == 512 * sizeof(float));
  float first;
  std::memcpy(&first, loaded.front().bytes.data(), sizeof(first));
  CHECK(first == 1.5f);
}

TEST_CASE("intgemm payload includes a multiplier and optional padding", "[binary]") {
  using namespace marian;
  using io::binary::intgemmOutputBytes;
  io::Item item;
  item.shape = Shape{64, 8};
  for(auto type : {Type::intgemm8, Type::intgemm16}) {
    item.type = type;
    const size_t bytes = 512 * (type == Type::intgemm8 ? 1 : 2) + sizeof(float);
    for(bool embedding : {false, true}) {
      CHECK(intgemmOutputBytes(item, bytes, embedding) == (embedding ? 512 * sizeof(float) : bytes));
      CHECK(intgemmOutputBytes(item, bytes + 252, embedding) == (embedding ? 512 * sizeof(float) : bytes + 252));
      CHECK_THROWS_AS(intgemmOutputBytes(item, bytes - 1, embedding), std::runtime_error);
      CHECK_THROWS_AS(intgemmOutputBytes(item, 0, embedding), std::runtime_error);
      CHECK_THROWS_AS(intgemmOutputBytes(item, bytes / 2, embedding), std::runtime_error);
    }
  }
}

TEST_CASE("intgemm tile constraints apply only to tiled weights", "[binary]") {
  using namespace marian;
  using io::binary::intgemmOutputBytes;
  io::Item item;
  for(auto type : {Type::intgemm8, Type::intgemm16}) {
    item.type = type;
    const size_t width = type == Type::intgemm8 ? 1 : 2;
    for(auto shape : {Shape{64, 9}, Shape{65, 8}}) {
      item.shape = shape;
      const size_t count = shape.elements();
      const size_t bytes = count * width + sizeof(float);
      CHECK(intgemmOutputBytes(item, bytes, true) == count * sizeof(float));
#if defined(COMPILE_CPU) && !defined(ARM) && (defined(USE_INTGEMM) || defined(WASM))
      CHECK_THROWS_AS(intgemmOutputBytes(item, bytes, false), std::runtime_error);
#else
      CHECK(intgemmOutputBytes(item, bytes, false) == bytes);
#endif
    }
    item.shape = Shape{2, 32, 8};
    const size_t full = 512 * width + sizeof(float);
    CHECK(intgemmOutputBytes(item, full, false) == full);
  }
  item.shape = Shape{32, 8};
  item.type = Type::intgemm16;
  CHECK(intgemmOutputBytes(item, 516, false) == 516);
#if defined(COMPILE_CPU) && !defined(ARM) && (defined(USE_INTGEMM) || defined(WASM))
  item.type = Type::intgemm8;
  CHECK_THROWS_AS(intgemmOutputBytes(item, 260, false), std::runtime_error);
#endif
}

TEST_CASE("intgemm rejects invalid dimensions before multiplying", "[binary]") {
  using namespace marian;
  io::Item item;
  item.type = Type::intgemm8;
  for(auto shape : {Shape{0, 8}, Shape{-1, 8}, Shape{std::numeric_limits<int>::max(), 2}}) {
    item.shape = shape;
    CHECK_THROWS_AS(io::binary::intgemmOutputBytes(item, 4096, false), std::runtime_error);
  }
  item.shape.resize(0);
  CHECK_THROWS_AS(io::binary::intgemmOutputBytes(item, 4096, false), std::runtime_error);
}
