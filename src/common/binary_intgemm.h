#pragma once

#include "common/io_item.h"

#include <limits>
#include <stdexcept>

namespace marian {
namespace io {
namespace binary {

// Return the destination size after checking the on-disk quantized payload.
inline size_t intgemmOutputBytes(const Item& item, uint64_t length, bool embedding) {
  const size_t width = item.type == Type::intgemm8 ? sizeof(int8_t) : sizeof(int16_t);
  if(item.shape.size() == 0 || length > item.bytes.max_size())
    throw std::runtime_error("Invalid intgemm tensor size: " + item.name);

  // Shape::elements() and the matrix kernels use signed int products.
  int elements = 1;
  for(int dim : item.shape) {
    if(dim <= 0 || elements > std::numeric_limits<int>::max() / dim)
      throw std::runtime_error("Invalid intgemm tensor shape: " + item.name);
    elements *= dim;
  }

  // Both conversion paths read a float multiplier after the matrix.
  // The format permits additional alignment padding after that float.
  const size_t count = static_cast<size_t>(elements);
  if(length < sizeof(float) || count > (length - sizeof(float)) / width)
    throw std::runtime_error("Intgemm tensor exceeds its data length: " + item.name);
  if(!embedding) {
#if defined(COMPILE_CPU) && !defined(ARM) && (defined(USE_INTGEMM) || defined(WASM))
    // PrepareBQuantizedTransposed processes whole tiles. ARM copies directly.
    const int columns = item.shape[-1];
    const int rows = elements / columns;
    const int tileRows = item.type == Type::intgemm8 ? 64 : 32;
    if(rows % tileRows != 0 || columns % 8 != 0)
      throw std::runtime_error("Unsupported intgemm tile dimensions: " + item.name);
#endif
    return static_cast<size_t>(length);
  }
  if(count > item.bytes.max_size() / sizeof(float))
    throw std::runtime_error("Intgemm embedding is too large: " + item.name);
  return count * sizeof(float);
}

} // namespace binary
} // namespace io
} // namespace marian
