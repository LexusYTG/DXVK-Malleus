#include "dxvk_device.h"

namespace dxvk {
  
  DxvkUnboundResources::DxvkUnboundResources(DxvkDevice* dev)
  : m_device(dev) {

  }
  
  
  DxvkUnboundResources::~DxvkUnboundResources() {
    
  }


  DxvkResourceBufferInfo DxvkUnboundResources::bufferInfo() {
    if (unlikely(!m_bufferCreated.load())) {
      std::lock_guard lock(m_mutex);

      if (!m_bufferCreated.load()) {
        m_buffer = createBuffer();
        m_bufferCreated.store(true);
      }
    }

    return m_buffer->getSliceInfo();;
  }


  DxvkSamplerDescriptor DxvkUnboundResources::samplerInfo() {
    if (unlikely(!m_samplerCreated.load())) {
      std::lock_guard lock(m_mutex);

      if (!m_samplerCreated.load()) {
        m_sampler = createSampler();
        m_samplerCreated.store(true);
      }
    }

    return m_sampler->getDescriptor();
  }


  Rc<DxvkSampler> DxvkUnboundResources::createSampler() {
    DxvkSamplerKey info;
    info.setFilter(VK_FILTER_LINEAR, VK_FILTER_LINEAR, VK_SAMPLER_MIPMAP_MODE_LINEAR);
    info.setLodRange(-256.0f, 256.0f, 0.0f);
    info.setAddressModes(
      VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
      VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
      VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    info.setReduction(VK_SAMPLER_REDUCTION_MODE_WEIGHTED_AVERAGE);

    return m_device->createSampler(info);
  }
  
  
  Rc<DxvkBuffer> DxvkUnboundResources::createBuffer() {
    DxvkBufferCreateInfo info;
    info.size       = MaxUniformBufferSize;
    info.usage      = VK_BUFFER_USAGE_TRANSFER_DST_BIT
                    | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT
                    | VK_BUFFER_USAGE_INDEX_BUFFER_BIT
                    | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
                    | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
                    | VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT
                    | VK_BUFFER_USAGE_STORAGE_TEXEL_BUFFER_BIT
                    | VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT;
    info.stages     = VK_PIPELINE_STAGE_TRANSFER_BIT
                    | m_device->getShaderPipelineStages();
    info.access     = VK_ACCESS_UNIFORM_READ_BIT
                    | VK_ACCESS_SHADER_READ_BIT
                    | VK_ACCESS_SHADER_WRITE_BIT;
    info.debugName  = "Null buffer";
    
    Rc<DxvkBuffer> buffer = m_device->createBuffer(info,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    std::memset(buffer->mapPtr(0), 0, info.size);
    return buffer;
  }
  

  Rc<DxvkImageView> DxvkUnboundResources::imageView(VkImageViewType type, bool storage, bool* created) {
    std::lock_guard lock(m_mutex);
    auto& slot = m_views[storage ? 1u : 0u][uint32_t(type)];
    *created = !slot;
    if (!slot) slot = createImageView(type, storage);
    return slot;
  }

  Rc<DxvkBufferView> DxvkUnboundResources::texelView() {
    bufferInfo();
    std::lock_guard lock(m_mutex);
    if (!m_texelView) {
      DxvkBufferViewKey key;
      key.format = VK_FORMAT_R32_UINT;
      key.usage  = VkBufferUsageFlagBits(VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT
                 | VK_BUFFER_USAGE_STORAGE_TEXEL_BUFFER_BIT);
      key.offset = 0;
      key.size   = MaxUniformBufferSize;
      m_texelView = m_buffer->createView(key);
    }
    return m_texelView;
  }

  Rc<DxvkImageView> DxvkUnboundResources::createImageView(VkImageViewType type, bool storage) {
    bool isCube = type == VK_IMAGE_VIEW_TYPE_CUBE || type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    bool is1D   = type == VK_IMAGE_VIEW_TYPE_1D   || type == VK_IMAGE_VIEW_TYPE_1D_ARRAY;
    bool is3D   = type == VK_IMAGE_VIEW_TYPE_3D;

    DxvkImageCreateInfo info;
    info.type        = is3D ? VK_IMAGE_TYPE_3D : (is1D ? VK_IMAGE_TYPE_1D : VK_IMAGE_TYPE_2D);
    info.format      = VK_FORMAT_R8G8B8A8_UNORM;
    info.flags       = isCube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0u;
    info.sampleCount = VK_SAMPLE_COUNT_1_BIT;
    info.extent      = { 1u, 1u, 1u };
    info.numLayers   = isCube ? 6u : 1u;
    info.mipLevels   = 1u;
    info.usage       = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT
                     | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.stages      = VK_PIPELINE_STAGE_TRANSFER_BIT | m_device->getShaderPipelineStages();
    info.access      = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT
                     | VK_ACCESS_TRANSFER_WRITE_BIT;
    info.layout      = VK_IMAGE_LAYOUT_GENERAL;
    info.debugName   = "Null image";

    Rc<DxvkImage> image = m_device->createImage(info, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    DxvkImageViewKey key;
    key.viewType   = type;
    key.usage      = storage ? VK_IMAGE_USAGE_STORAGE_BIT : VK_IMAGE_USAGE_SAMPLED_BIT;
    key.format     = info.format;
    key.aspects    = VK_IMAGE_ASPECT_COLOR_BIT;
    key.mipIndex   = 0;
    key.mipCount   = 1;
    key.layerIndex = 0;
    key.layerCount = isCube ? 6u : 1u;
    return image->createView(key);
  }

}
