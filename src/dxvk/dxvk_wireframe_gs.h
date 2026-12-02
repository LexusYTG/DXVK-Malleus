#pragma once
#include "../spirv/spirv_code_buffer.h"

namespace dxvk {

  // Location libre (maximo usado + 1) donde el GS exporta (z, w) para depthClamp.
  inline uint32_t dxvkDepthClampLocation(uint32_t mask, uint32_t clipLocation, uint32_t clipCount) {
    for (uint32_t n = 0u; n < (clipCount + 3u) / 4u; n++)
      mask |= 1u << (clipLocation + n);
    uint32_t loc = 0u;
    while (mask) { loc++; mask >>= 1u; }
    return loc;
  }

  // GS inyectado. prim: 1=points 2=lines 3=triangles.
  SpirvCodeBuffer dxvkBuildInjectedGs(
    uint32_t locationMask, uint32_t clipLocation, uint32_t clipCount,
    uint32_t cullMask, uint32_t prim, bool wireframe, bool depthClamp);

}
