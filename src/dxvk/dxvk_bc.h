#pragma once

#include "dxvk_include.h"

namespace dxvk {

  // Malleus: la G52 no tiene BC. BC1-BC5 UNORM/SRGB viven fisicamente
  // en RGBA8 UNORM y se decodifican por compute. BC6H/BC7/SNORM: sin mapear.
  inline VkFormat dxvkBcPhysicalFormat(VkFormat f) {
    switch (f) {
      case VK_FORMAT_BC1_RGB_UNORM_BLOCK:  case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
      case VK_FORMAT_BC1_RGBA_UNORM_BLOCK: case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
      case VK_FORMAT_BC2_UNORM_BLOCK:      case VK_FORMAT_BC2_SRGB_BLOCK:
      case VK_FORMAT_BC3_UNORM_BLOCK:      case VK_FORMAT_BC3_SRGB_BLOCK:
      case VK_FORMAT_BC4_UNORM_BLOCK:      case VK_FORMAT_BC5_UNORM_BLOCK:
      case VK_FORMAT_BC7_UNORM_BLOCK:      case VK_FORMAT_BC7_SRGB_BLOCK:
        return VK_FORMAT_R8G8B8A8_UNORM;
      case VK_FORMAT_BC4_SNORM_BLOCK:
      case VK_FORMAT_BC5_SNORM_BLOCK:
        return VK_FORMAT_R8G8B8A8_SNORM;
      case VK_FORMAT_BC6H_UFLOAT_BLOCK:
      case VK_FORMAT_BC6H_SFLOAT_BLOCK:
        return VK_FORMAT_R16G16B16A16_SFLOAT;
      default:
        return f;
    }
  }

  // Formato de vista fisico para un formato logico BC (SRGB conserva SRGB).
  inline VkFormat dxvkBcViewFormat(VkFormat f) {
    switch (f) {
      case VK_FORMAT_BC1_RGB_SRGB_BLOCK:  case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
      case VK_FORMAT_BC2_SRGB_BLOCK:      case VK_FORMAT_BC3_SRGB_BLOCK:
      case VK_FORMAT_BC7_SRGB_BLOCK:
        return VK_FORMAT_R8G8B8A8_SRGB;
      default:
        return dxvkBcPhysicalFormat(f);
    }
  }

  inline bool dxvkIsEmulatedBc(VkFormat f) {
    return dxvkBcPhysicalFormat(f) != f;
  }

}
