#include <vector>
#include "dxvk_wireframe_gs.h"

namespace dxvk {

  SpirvCodeBuffer dxvkBuildInjectedGs(
      uint32_t locationMask, uint32_t clipLocation, uint32_t clipCount,
      uint32_t cullMask, uint32_t prim, bool wireframe, bool depthClamp) {
    const uint32_t depthLoc = depthClamp
      ? dxvkDepthClampLocation(locationMask, clipLocation, clipCount) : 0u;

    for (uint32_t n = 0u; n < (clipCount + 3u) / 4u; n++)
      locationMask |= 1u << (clipLocation + n);

    const uint32_t nIn = prim;
    const bool lineOut = wireframe && prim == 3u;

    std::vector<uint32_t> code = { 0x07230203u, 0x00010000u, 0u, 0u, 0u };
    uint32_t nextId = 1u;
    auto newId = [&] () { return nextId++; };
    auto op = [&] (uint32_t opcode, const std::vector<uint32_t>& w) {
      code.push_back(((uint32_t(w.size()) + 1u) << 16) | opcode);
      code.insert(code.end(), w.begin(), w.end());
    };

    uint32_t tVoid = newId(), tFn = newId(), tBool = newId(), tFloat = newId();
    uint32_t tUint = newId(), tVec4 = newId(), tVec2 = newId(), zero = newId();
    uint32_t c[4];
    for (uint32_t i = 0u; i < 4u; i++) c[i] = newId();
    uint32_t tArr = newId(), tPtrInArr = newId(), tPtrInVec = newId();
    uint32_t tPtrOutVec = newId(), tPtrOutVec2 = newId();
    uint32_t vInPos = newId(), vOutPos = newId(), vDepth = newId();

    struct Loc { uint32_t l, in, out; };
    std::vector<Loc> locs;
    for (uint32_t m = locationMask, l = 0u; m; m >>= 1u, l++) {
      if (m & 1u) { Loc e = { l, newId(), newId() }; locs.push_back(e); }
    }
    uint32_t fMain = newId(), label = newId();

    op(17, { 1u });
    op(17, { 2u });
    op(14, { 0u, 1u });

    std::vector<uint32_t> ep = { 3u, fMain, 0x6e69616du, 0u, vInPos, vOutPos };
    for (auto& e : locs) { ep.push_back(e.in); ep.push_back(e.out); }
    if (depthClamp) ep.push_back(vDepth);
    op(15, ep);

    op(16, { fMain, nIn == 1u ? 19u : (nIn == 2u ? 20u : 22u) });
    uint32_t outVerts = nIn;
    if (lineOut) { op(16, { fMain, 28u }); outVerts = 4u; }
    else op(16, { fMain, nIn == 1u ? 27u : (nIn == 2u ? 28u : 29u) });
    op(16, { fMain, 26u, outVerts });
    op(16, { fMain, 0u, 1u });

    op(71, { vInPos, 11u, 0u });
    op(71, { vOutPos, 11u, 0u });
    for (auto& e : locs) {
      op(71, { e.in,  30u, e.l });
      op(71, { e.out, 30u, e.l });
    }
    if (depthClamp) op(71, { vDepth, 30u, depthLoc });

    op(19, { tVoid });
    op(33, { tFn, tVoid });
    op(20, { tBool });
    op(22, { tFloat, 32u });
    op(21, { tUint, 32u, 0u });
    op(23, { tVec4, tFloat, 4u });
    op(23, { tVec2, tFloat, 2u });
    op(43, { tFloat, zero, 0u });
    for (uint32_t i = 0u; i < 4u; i++) op(43, { tUint, c[i], i });
    op(28, { tArr, tVec4, c[nIn] });
    op(32, { tPtrInArr, 1u, tArr });
    op(32, { tPtrInVec, 1u, tVec4 });
    op(32, { tPtrOutVec, 3u, tVec4 });
    if (depthClamp) op(32, { tPtrOutVec2, 3u, tVec2 });
    op(59, { tPtrInArr, vInPos, 1u });
    op(59, { tPtrOutVec, vOutPos, 3u });
    if (depthClamp) op(59, { tPtrOutVec2, vDepth, 3u });
    for (auto& e : locs) {
      op(59, { tPtrInArr, e.in, 1u });
      op(59, { tPtrOutVec, e.out, 3u });
    }

    op(54, { tVoid, fMain, 0u, tFn });
    op(248, { label });

    // Cull: culled = OR_i ( AND_k (dist_i(v_k) < 0) )
    uint32_t culled = 0u;
    for (uint32_t i = 0u; i < 8u; i++) {
      if (!((cullMask >> i) & 1u))
        continue;
      uint32_t loc = clipLocation + i / 4u, comp = i % 4u, in = 0u;
      for (auto& e : locs) if (e.l == loc) in = e.in;
      if (!in)
        continue;
      uint32_t all = 0u;
      for (uint32_t k = 0u; k < nIn; k++) {
        uint32_t p = newId(), v = newId(), x = newId(), lt = newId();
        op(65, { tPtrInVec, p, in, c[k] });
        op(61, { tVec4, v, p });
        op(81, { tFloat, x, v, comp });
        op(184, { tBool, lt, x, zero });
        if (!all) all = lt;
        else { uint32_t a = newId(); op(167, { tBool, a, all, lt }); all = a; }
      }
      if (!culled) culled = all;
      else { uint32_t o = newId(); op(166, { tBool, o, culled, all }); culled = o; }
    }

    uint32_t lEmit = 0u, lMerge = 0u;
    if (culled) {
      lEmit = newId(); lMerge = newId();
      uint32_t keep = newId();
      op(168, { tBool, keep, culled });
      op(247, { lMerge, 0u });
      op(250, { keep, lEmit, lMerge });
      op(248, { lEmit });
    }

    std::vector<uint32_t> order;
    if (lineOut) order = { 0u, 1u, 2u, 0u };
    else for (uint32_t k = 0u; k < nIn; k++) order.push_back(k);

    for (uint32_t k : order) {
      uint32_t p = newId(), v = newId(), outV = 0u;
      op(65, { tPtrInVec, p, vInPos, c[k] });
      op(61, { tVec4, v, p });
      outV = v;
      if (depthClamp) {
        // posicion con z=0 (nunca se recorta por z); (z, w) originales a un varying
        uint32_t z = newId(), w = newId(), zw = newId(), nv = newId();
        op(81, { tFloat, z, v, 2u });
        op(81, { tFloat, w, v, 3u });
        op(80, { tVec2, zw, z, w });
        op(62, { vDepth, zw });
        op(82, { tVec4, nv, zero, v, 2u });
        outV = nv;
      }
      op(62, { vOutPos, outV });
      for (auto& e : locs) {
        uint32_t q = newId(), w = newId();
        op(65, { tPtrInVec, q, e.in, c[k] });
        op(61, { tVec4, w, q });
        op(62, { e.out, w });
      }
      op(218, { });
    }
    op(219, { });

    if (culled) {
      op(249, { lMerge });
      op(248, { lMerge });
    }
    op(253, { });
    op(56, { });

    code[3] = nextId;
    return SpirvCodeBuffer(uint32_t(code.size()), code.data());
  }

}
