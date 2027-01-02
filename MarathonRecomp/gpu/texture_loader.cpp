#include "video.h"

#include <bc_diff.h>
#include <decompressor.h>
#include <kernel/function.h>
#include <kernel/memory.h>
#include <res/bc_diff/button_bc_diff.bin.h>

static D3DXBRTYPE ConvertType(ddspp::TextureType type)
{
    switch (type)
    {
    case ddspp::Texture1D:
        return D3DXBRTYPE_LINETEXTURE;
    case ddspp::Texture2D:
        return D3DXBRTYPE_TEXTURE;
    case ddspp::Cubemap:
        return D3DXBRTYPE_CUBETEXTURE;
    case ddspp::Texture3D:
        return D3DXBRTYPE_VOLUMETEXTURE;
    default:
        assert(false && "Unknown texture type from DDS.");
        return D3DXBRTYPE_TEXTURE;
    }
}

static RenderTextureDimension ConvertTextureDimension(ddspp::TextureType type)
{
    switch (type)
    {
    case ddspp::Texture1D:
        return RenderTextureDimension::TEXTURE_1D;
    case ddspp::Texture2D:
    case ddspp::Cubemap:
        return RenderTextureDimension::TEXTURE_2D;
    case ddspp::Texture3D:
        return RenderTextureDimension::TEXTURE_3D;
    default:
        assert(false && "Unknown texture type from DDS.");
        return RenderTextureDimension::UNKNOWN;
    }
}

static RenderTextureViewDimension ConvertTextureViewDimension(ddspp::TextureType type)
{
    switch (type)
    {
    case ddspp::Texture1D:
        return RenderTextureViewDimension::TEXTURE_1D;
    case ddspp::Texture2D:
        return RenderTextureViewDimension::TEXTURE_2D;
    case ddspp::Texture3D:
        return RenderTextureViewDimension::TEXTURE_3D;
    case ddspp::Cubemap:
        return RenderTextureViewDimension::TEXTURE_CUBE;
    default:
        assert(false && "Unknown texture type from DDS.");
        return RenderTextureViewDimension::UNKNOWN;
    }
}

static RenderFormat ConvertDXGIFormat(ddspp::DXGIFormat format)
{
    switch (format)
    {
    case ddspp::R32G32B32A32_TYPELESS:
        return RenderFormat::R32G32B32A32_TYPELESS;
    case ddspp::R32G32B32A32_FLOAT:
        return RenderFormat::R32G32B32A32_FLOAT;
    case ddspp::R32G32B32A32_UINT:
        return RenderFormat::R32G32B32A32_UINT;
    case ddspp::R32G32B32A32_SINT:
        return RenderFormat::R32G32B32A32_SINT;
    case ddspp::R32G32B32_TYPELESS:
        return RenderFormat::R32G32B32_TYPELESS;
    case ddspp::R32G32B32_FLOAT:
        return RenderFormat::R32G32B32_FLOAT;
    case ddspp::R32G32B32_UINT:
        return RenderFormat::R32G32B32_UINT;
    case ddspp::R32G32B32_SINT:
        return RenderFormat::R32G32B32_SINT;
    case ddspp::R16G16B16A16_TYPELESS:
        return RenderFormat::R16G16B16A16_TYPELESS;
    case ddspp::R16G16B16A16_FLOAT:
        return RenderFormat::R16G16B16A16_FLOAT;
    case ddspp::R16G16B16A16_UNORM:
        return RenderFormat::R16G16B16A16_UNORM;
    case ddspp::R16G16B16A16_UINT:
        return RenderFormat::R16G16B16A16_UINT;
    case ddspp::R16G16B16A16_SNORM:
        return RenderFormat::R16G16B16A16_SNORM;
    case ddspp::R16G16B16A16_SINT:
        return RenderFormat::R16G16B16A16_SINT;
    case ddspp::R32G32_TYPELESS:
        return RenderFormat::R32G32_TYPELESS;
    case ddspp::R32G32_FLOAT:
        return RenderFormat::R32G32_FLOAT;
    case ddspp::R32G32_UINT:
        return RenderFormat::R32G32_UINT;
    case ddspp::R32G32_SINT:
        return RenderFormat::R32G32_SINT;
    case ddspp::R8G8B8A8_TYPELESS:
        return RenderFormat::R8G8B8A8_TYPELESS;
    case ddspp::R8G8B8A8_UNORM:
        return RenderFormat::R8G8B8A8_UNORM;
    case ddspp::R8G8B8A8_UINT:
        return RenderFormat::R8G8B8A8_UINT;
    case ddspp::R8G8B8A8_SNORM:
        return RenderFormat::R8G8B8A8_SNORM;
    case ddspp::R8G8B8A8_SINT:
        return RenderFormat::R8G8B8A8_SINT;
    case ddspp::B8G8R8A8_UNORM:
        return RenderFormat::B8G8R8A8_UNORM;
    case ddspp::B8G8R8X8_UNORM:
        return RenderFormat::B8G8R8A8_UNORM;
    case ddspp::R16G16_TYPELESS:
        return RenderFormat::R16G16_TYPELESS;
    case ddspp::R16G16_FLOAT:
        return RenderFormat::R16G16_FLOAT;
    case ddspp::R16G16_UNORM:
        return RenderFormat::R16G16_UNORM;
    case ddspp::R16G16_UINT:
        return RenderFormat::R16G16_UINT;
    case ddspp::R16G16_SNORM:
        return RenderFormat::R16G16_SNORM;
    case ddspp::R16G16_SINT:
        return RenderFormat::R16G16_SINT;
    case ddspp::R32_TYPELESS:
        return RenderFormat::R32_TYPELESS;
    case ddspp::D32_FLOAT:
        return RenderFormat::D32_FLOAT;
    case ddspp::R32_FLOAT:
        return RenderFormat::R32_FLOAT;
    case ddspp::R32_UINT:
        return RenderFormat::R32_UINT;
    case ddspp::R32_SINT:
        return RenderFormat::R32_SINT;
    case ddspp::R8G8_TYPELESS:
        return RenderFormat::R8G8_TYPELESS;
    case ddspp::R8G8_UNORM:
        return RenderFormat::R8G8_UNORM;
    case ddspp::R8G8_UINT:
        return RenderFormat::R8G8_UINT;
    case ddspp::R8G8_SNORM:
        return RenderFormat::R8G8_SNORM;
    case ddspp::R8G8_SINT:
        return RenderFormat::R8G8_SINT;
    case ddspp::R16_TYPELESS:
        return RenderFormat::R16_TYPELESS;
    case ddspp::R16_FLOAT:
        return RenderFormat::R16_FLOAT;
    case ddspp::D16_UNORM:
        return RenderFormat::D16_UNORM;
    case ddspp::R16_UNORM:
        return RenderFormat::R16_UNORM;
    case ddspp::R16_UINT:
        return RenderFormat::R16_UINT;
    case ddspp::R16_SNORM:
        return RenderFormat::R16_SNORM;
    case ddspp::R16_SINT:
        return RenderFormat::R16_SINT;
    case ddspp::R8_TYPELESS:
        return RenderFormat::R8_TYPELESS;
    case ddspp::R8_UNORM:
    case ddspp::A8_UNORM:
        return RenderFormat::R8_UNORM;
    case ddspp::R8_UINT:
        return RenderFormat::R8_UINT;
    case ddspp::R8_SNORM:
        return RenderFormat::R8_SNORM;
    case ddspp::R8_SINT:
        return RenderFormat::R8_SINT;
    case ddspp::BC1_TYPELESS:
        return RenderFormat::BC1_TYPELESS;
    case ddspp::BC1_UNORM:
        return RenderFormat::BC1_UNORM;
    case ddspp::BC1_UNORM_SRGB:
        return RenderFormat::BC1_UNORM_SRGB;
    case ddspp::BC2_TYPELESS:
        return RenderFormat::BC2_TYPELESS;
    case ddspp::BC2_UNORM:
        return RenderFormat::BC2_UNORM;
    case ddspp::BC2_UNORM_SRGB:
        return RenderFormat::BC2_UNORM_SRGB;
    case ddspp::BC3_TYPELESS:
        return RenderFormat::BC3_TYPELESS;
    case ddspp::BC3_UNORM:
        return RenderFormat::BC3_UNORM;
    case ddspp::BC3_UNORM_SRGB:
        return RenderFormat::BC3_UNORM_SRGB;
    case ddspp::BC4_TYPELESS:
        return RenderFormat::BC4_TYPELESS;
    case ddspp::BC4_UNORM:
        return RenderFormat::BC4_UNORM;
    case ddspp::BC4_SNORM:
        return RenderFormat::BC4_SNORM;
    case ddspp::BC5_TYPELESS:
        return RenderFormat::BC5_TYPELESS;
    case ddspp::BC5_UNORM:
        return RenderFormat::BC5_UNORM;
    case ddspp::BC5_SNORM:
        return RenderFormat::BC5_SNORM;
    case ddspp::BC6H_TYPELESS:
        return RenderFormat::BC6H_TYPELESS;
    case ddspp::BC6H_UF16:
        return RenderFormat::BC6H_UF16;
    case ddspp::BC6H_SF16:
        return RenderFormat::BC6H_SF16;
    case ddspp::BC7_TYPELESS:
        return RenderFormat::BC7_TYPELESS;
    case ddspp::BC7_UNORM:
        return RenderFormat::BC7_UNORM;
    case ddspp::BC7_UNORM_SRGB:
        return RenderFormat::BC7_UNORM_SRGB;
    case ddspp::B5G6R5_UNORM:
        return RenderFormat::B5G6R5_UNORM;
    case ddspp::B5G5R5A1_UNORM:
        return RenderFormat::B5G5R5A1_UNORM;
    default:
        LOGFN_ERROR("Unsupported format from DDS: {:d}\n", (uint32_t)format);
        __builtin_trap();
        return RenderFormat::UNKNOWN;
    }
}

// Some old pictures store their colours in a way that graphics cards don't know, such as 16 bits without transparency.
// Turns them into 32 bits per pixel. Returns nothing when there is no need to.
static std::vector<uint8_t> ConvertOldPicture(const uint8_t* data, size_t dataSize)
{
    constexpr size_t HEADER_SIZE = 128;
    constexpr uint32_t HAS_COLOURS = 0x40;
    constexpr uint32_t HAS_ALPHA = 0x1;

    uint32_t header[HEADER_SIZE / 4];

    if (dataSize < HEADER_SIZE)
        return {};

    memcpy(header, data, HEADER_SIZE);

    const auto bytes = header[22] / 8;

    if (!(header[20] & HAS_COLOURS) || bytes < 2 || bytes > 4)
        return {};

    uint32_t masks[] = { header[23], header[24], header[25], (header[20] & HAS_ALPHA) ? header[26] : 0 };

    if (!masks[0] || !masks[1] || !masks[2])
        return {};

    const auto count = (dataSize - HEADER_SIZE) / bytes;

    std::vector<uint8_t> result(HEADER_SIZE + count * 4);

    for (size_t i = 0; i < count; i++)
    {
        uint32_t pixel{};
        memcpy(&pixel, data + HEADER_SIZE + i * bytes, bytes);

        const auto get = [&](uint32_t mask) -> uint8_t
        {
            const auto shift = std::countr_zero(mask);
            return uint8_t(uint64_t((pixel & mask) >> shift) * 255 / (mask >> shift));
        };

        const auto pTarget = result.data() + HEADER_SIZE + i * 4;

        pTarget[0] = get(masks[2]);
        pTarget[1] = get(masks[1]);
        pTarget[2] = get(masks[0]);
        pTarget[3] = masks[3] ? get(masks[3]) : 255;
    }

    header[5] = header[4] * 4;
    header[20] = HAS_COLOURS | HAS_ALPHA;
    header[22] = 32;
    header[23] = 0x00FF0000;
    header[24] = 0x0000FF00;
    header[25] = 0x000000FF;
    header[26] = 0xFF000000;
    memcpy(result.data(), header, HEADER_SIZE);

    return result;
}

static bool LoadTexture(GuestTexture& texture, const uint8_t* data, size_t dataSize, RenderComponentMapping componentMapping)
{
    ddspp::Descriptor ddsDesc;
    if (ddspp::decode_header((unsigned char *)(data), ddsDesc) != ddspp::Error)
    {
        if (ddsDesc.format == ddspp::UNKNOWN)
        {
            if (const auto converted = ConvertOldPicture(data, dataSize); !converted.empty() && ddspp::decode_header(const_cast<uint8_t*>(converted.data()), ddsDesc) != ddspp::Error && ddsDesc.format != ddspp::UNKNOWN)
                return LoadTexture(texture, converted.data(), converted.size(), componentMapping);
        }

        RenderTextureDesc desc;
        desc.dimension = ConvertTextureDimension(ddsDesc.type);
        desc.width = ddsDesc.width;
        desc.height = ddsDesc.height;
        desc.depth = ddsDesc.depth;
        desc.mipLevels = ddsDesc.numMips;
        desc.arraySize = ddsDesc.type == ddspp::TextureType::Cubemap ? ddsDesc.arraySize * 6 : ddsDesc.arraySize;
        desc.format = ConvertDXGIFormat(ddsDesc.format);
        desc.flags = ddsDesc.type == ddspp::TextureType::Cubemap ? RenderTextureFlag::CUBE : RenderTextureFlag::NONE;

        RenderTextureViewDesc viewDesc;
        viewDesc.format = desc.format;
        viewDesc.dimension = ConvertTextureViewDimension(ddsDesc.type);
        viewDesc.mipLevels = ddsDesc.numMips;

        if (ddsDesc.format == ddspp::A8_UNORM)
        {
            // Map A8_UNORM to R8_UNORM for compatability
            componentMapping = RenderComponentMapping(RenderSwizzle::ZERO, RenderSwizzle::ZERO, RenderSwizzle::ZERO, RenderSwizzle::R);
        }

        viewDesc.componentMapping = componentMapping;

        texture.type = ConvertType(ddsDesc.type);
        texture.textureHolder = Video::GetRenderDevice()->createTexture(desc);
        texture.texture = texture.textureHolder.get();
        texture.viewDimension = viewDesc.dimension;
        texture.format = viewDesc.format;
        texture.layout = RenderTextureLayout::COPY_DEST;
        texture.textureView = texture.texture->createTextureView(viewDesc);
        texture.descriptorIndex = g_textureDescriptorAllocator.allocate();
        g_textureDescriptorSet->setTexture(texture.descriptorIndex, texture.texture, RenderTextureLayout::SHADER_READ, texture.textureView.get());

        texture.width = ddsDesc.width;
        texture.height = ddsDesc.height;
        texture.depth = ddsDesc.depth;
        texture.mipLevels = viewDesc.mipLevels;
        texture.guestFormat = ddsDesc.format;

        struct Slice
        {
            uint32_t width;
            uint32_t height;
            uint32_t depth;
            uint32_t srcOffset;
            uint32_t dstOffset;
            uint32_t srcRowPitch;
            uint32_t dstRowPitch;
            uint32_t rowCount;
        };

        std::vector<Slice> slices;
        uint32_t curSrcOffset = 0;
        uint32_t curDstOffset = 0;

        for (uint32_t arraySlice = 0; arraySlice < desc.arraySize; arraySlice++)
        {
            for (uint32_t mipSlice = 0; mipSlice < ddsDesc.numMips; mipSlice++)
            {
                auto& slice = slices.emplace_back();

                slice.width = std::max(1u, ddsDesc.width >> mipSlice);
                slice.height = std::max(1u, ddsDesc.height >> mipSlice);
                slice.depth = std::max(1u, ddsDesc.depth >> mipSlice);
                slice.srcOffset = curSrcOffset;
                slice.dstOffset = curDstOffset;
                uint32_t rowPitch = ((slice.width + ddsDesc.blockWidth - 1) / ddsDesc.blockWidth) * ddsDesc.bitsPerPixelOrBlock;
                slice.srcRowPitch = (rowPitch + 7) / 8;
                slice.dstRowPitch = (slice.srcRowPitch + PITCH_ALIGNMENT - 1) & ~(PITCH_ALIGNMENT - 1);
                slice.rowCount = (slice.height + ddsDesc.blockHeight - 1) / ddsDesc.blockHeight;

                curSrcOffset += slice.srcRowPitch * slice.rowCount * slice.depth;
                curDstOffset += (slice.dstRowPitch * slice.rowCount * slice.depth + PLACEMENT_ALIGNMENT - 1) & ~(PLACEMENT_ALIGNMENT - 1);
            }
        }

        auto uploadBuffer = Video::GetRenderDevice()->createBuffer(RenderBufferDesc::UploadBuffer(curDstOffset));
        auto mappedMemory = static_cast<uint8_t*>(uploadBuffer->map());

        for (auto& slice : slices)
        {
            const uint8_t* srcData = data + ddsDesc.headerSize + slice.srcOffset;
            uint8_t* dstData = mappedMemory + slice.dstOffset;

            if (slice.srcRowPitch == slice.dstRowPitch)
            {
                memcpy(dstData, srcData, slice.srcRowPitch * slice.rowCount * slice.depth);
            }
            else
            {
                for (size_t i = 0; i < slice.rowCount * slice.depth; i++)
                {
                    memcpy(dstData, srcData, slice.srcRowPitch);
                    srcData += slice.srcRowPitch;
                    dstData += slice.dstRowPitch;
                }
            }
        }

        uploadBuffer->unmap();

        Video::ExecuteCopyCommandList([&](RenderCommandList* in_pCommandList)
        {
            in_pCommandList->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(texture.texture, RenderTextureLayout::COPY_DEST));

            for (size_t i = 0; i < slices.size(); i++)
            {
                auto& slice = slices[i];

                in_pCommandList->copyTextureRegion(
                    RenderTextureCopyLocation::Subresource(texture.texture, i % desc.mipLevels, i / desc.mipLevels),
                    RenderTextureCopyLocation::PlacedFootprint(uploadBuffer.get(), desc.format, slice.width, slice.height, slice.depth, (slice.dstRowPitch * 8) / ddsDesc.bitsPerPixelOrBlock * ddsDesc.blockWidth, slice.dstOffset));
            }
        });

        return true;
    }

    int width, height;
    void* stbImage = stbi_load_from_memory(data, dataSize, &width, &height, nullptr, 4);

    if (stbImage != nullptr)
    {
        texture.type = D3DXBRTYPE_TEXTURE;
        texture.textureHolder = Video::GetRenderDevice()->createTexture(RenderTextureDesc::Texture2D(width, height, 1, RenderFormat::R8G8B8A8_UNORM));
        texture.texture = texture.textureHolder.get();
        texture.viewDimension = RenderTextureViewDimension::TEXTURE_2D;
        texture.format = RenderFormat::R8G8B8A8_UNORM;
        texture.layout = RenderTextureLayout::COPY_DEST;

        texture.descriptorIndex = g_textureDescriptorAllocator.allocate();
        g_textureDescriptorSet->setTexture(texture.descriptorIndex, texture.texture, RenderTextureLayout::SHADER_READ);

        texture.width = width;
        texture.height = height;
        texture.depth = 1;
        texture.mipLevels = 1;
        texture.guestFormat = D3DXBFMT_A8B8G8R8;

        uint32_t rowPitch = (width * 4 + PITCH_ALIGNMENT - 1) & ~(PITCH_ALIGNMENT - 1);
        uint32_t slicePitch = rowPitch * height;

        auto uploadBuffer = Video::GetRenderDevice()->createBuffer(RenderBufferDesc::UploadBuffer(slicePitch));
        auto mappedMemory = static_cast<uint8_t*>(uploadBuffer->map());

        if (rowPitch == (width * 4))
        {
            memcpy(mappedMemory, stbImage, slicePitch);
        }
        else
        {
            auto data = static_cast<const uint8_t*>(stbImage);

            for (size_t i = 0; i < height; i++)
            {
                memcpy(mappedMemory, data, width * 4);
                data += width * 4;
                mappedMemory += rowPitch;
            }
        }

        uploadBuffer->unmap();

        stbi_image_free(stbImage);

        Video::ExecuteCopyCommandList([&](RenderCommandList* in_pCommandList)
        {
            in_pCommandList->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(texture.texture, RenderTextureLayout::COPY_DEST));

            in_pCommandList->copyTextureRegion(
            RenderTextureCopyLocation::Subresource(texture.texture, 0),
            RenderTextureCopyLocation::PlacedFootprint(uploadBuffer.get(), RenderFormat::R8G8B8A8_UNORM, width, height, 1, rowPitch / 4, 0));
        });

        return true;
    }

    return false;
}

std::unique_ptr<GuestTexture> LoadTexture(const uint8_t* data, size_t dataSize, RenderComponentMapping componentMapping)
{
    GuestTexture texture;

    if (LoadTexture(texture, data, dataSize, componentMapping))
        return std::make_unique<GuestTexture>(std::move(texture));

    return nullptr;
}

static void DiffPatchTexture(GuestTexture& texture, const uint8_t* data, uint32_t dataSize)
{
    static const std::unique_ptr<uint8_t[]> buttonBcDiff = decompressZstd(g_button_bc_diff, g_button_bc_diff_uncompressed_size);

    auto header = reinterpret_cast<BlockCompressionDiffPatchHeader*>(buttonBcDiff.get());
    auto entries = reinterpret_cast<BlockCompressionDiffPatchEntry*>(buttonBcDiff.get() + header->entriesOffset);
    auto end = entries + header->entryCount;

    auto hash = XXH3_64bits(data, dataSize);

    auto findResult = std::lower_bound(entries, end, hash, [](BlockCompressionDiffPatchEntry& lhs, XXH64_hash_t rhs)
    {
        return lhs.hash < rhs;
    });

    if (findResult != end && findResult->hash == hash)
    {
        auto patch = reinterpret_cast<BlockCompressionDiffPatch*>(buttonBcDiff.get() + findResult->patchesOffset);

        auto* patchedCopy = static_cast<uint8_t*>(g_memory.AllocPhysical(dataSize));
        memcpy(patchedCopy, data, dataSize);

        for (size_t i = 0; i < findResult->patchCount; i++)
        {
            assert(patch->destinationOffset + patch->patchBytesSize <= dataSize);
            memcpy(patchedCopy + patch->destinationOffset, buttonBcDiff.get() + patch->patchBytesOffset, patch->patchBytesSize);
            ++patch;
        }

        GuestTexture patchedTexture;

        if (LoadTexture(patchedTexture, patchedCopy, dataSize, {}))
            texture.patchedTexture = std::make_unique<GuestTexture>(std::move(patchedTexture));
    }
}

// The sheet with the life icons has a spare place. People without a picture of their own get a medal there.
static std::vector<uint8_t> PaintMedal(const uint8_t* data, size_t dataSize)
{
    constexpr size_t SIZE = 262272, HEADER = 128;
    constexpr int WIDTH = 256, CELL = 50, LEFT = 200, TOP = 100, SAMPLES = 4;

    if (dataSize != SIZE)
        return {};

    uint32_t hash = 2166136261u;

    for (size_t i = 0; i < dataSize; i++)
        hash = (hash ^ data[i]) * 16777619u;

    if (hash != 3608786465u)
        return {};

    std::vector<uint8_t> result(data, data + dataSize);

    struct Colour { float R, G, B, A; };

    const auto getColour = [](float x, float y) -> Colour
    {
        const auto dx = x - 25.0f, dy = y - 31.0f;
        const auto distance = sqrtf(dx * dx + dy * dy);

        // A star with five points.
        const auto angle = atan2f(dx, -dy) + 6.2831853f;
        const auto part = fabsf(fmodf(angle, 1.2566371f) - 0.6283185f) / 0.6283185f;
        const auto star = 4.2f + 5.8f * part * part;

        if (distance < star)
            return { 255, 246, 196, 1 };

        if (distance < 12.0f)
            return { 236 - dy * 2.5f, 178 - dy * 2.5f, 40, 1 };

        if (distance < 15.5f)
            return { 255, 222 - dy * 1.5f, 104, 1 };

        if (distance < 17.0f)
            return { 255, 255, 255, 1 };

        // The ribbon.
        const auto side = fabsf(dx) - (17.0f - y) * 0.55f;

        if (y > 2.0f && y < 19.0f && side > -1.0f && side < 9.0f)
            return side > 1.5f && side < 6.5f && y > 3.5f ? Colour{ 42, 92, 226, 1 } : Colour{ 255, 255, 255, 1 };

        return { 0, 0, 0, 0 };
    };

    for (int y = 0; y < CELL; y++)
    {
        for (int x = 0; x < CELL; x++)
        {
            Colour sum{};

            for (int i = 0; i < SAMPLES * SAMPLES; i++)
            {
                const auto colour = getColour(x + (i % SAMPLES + 0.5f) / SAMPLES, y + (i / SAMPLES + 0.5f) / SAMPLES);

                sum.R += colour.R * colour.A;
                sum.G += colour.G * colour.A;
                sum.B += colour.B * colour.A;
                sum.A += colour.A;
            }

            const auto pPixel = &result[HEADER + ((TOP + y) * WIDTH + LEFT + x) * 4];
            const auto count = std::max(sum.A, 1.0f);

            pPixel[0] = uint8_t(std::clamp(sum.B / count, 0.0f, 255.0f));
            pPixel[1] = uint8_t(std::clamp(sum.G / count, 0.0f, 255.0f));
            pPixel[2] = uint8_t(std::clamp(sum.R / count, 0.0f, 255.0f));
            pPixel[3] = uint8_t(sum.A * 255.0f / (SAMPLES * SAMPLES));
        }
    }

    return result;
}

static uint32_t D3DXCreateTextureFromFileInMemoryEx_Impl(
    GuestDevice* pDevice, const void* pSrcData, uint32_t SrcDataSize, uint32_t Width, uint32_t Height, uint32_t Depth,
    uint32_t MipLevels, uint32_t Usage, uint32_t Format, uint32_t Pool, uint32_t Filter, uint32_t MipFilter,
    uint32_t ColorKey, void* pSrcInfo, void* pPalette, uint32_t ResourceType, xpointer<GuestTexture>* ppTexture)
{
    if (pDevice == nullptr || pSrcData == nullptr || SrcDataSize == 0 || ppTexture == nullptr)
        return D3DXBERR_INVALIDCALL;

    auto* texture = g_memory.AllocPhysical<GuestTexture>();
    if (!texture)
        return D3DXBERR_OUTOFMEMORY;

    const auto medal = PaintMedal(static_cast<const uint8_t*>(pSrcData), SrcDataSize);

    if (!LoadTexture(*texture, medal.empty() ? static_cast<const uint8_t*>(pSrcData) : medal.data(), SrcDataSize, {}))
    {
        g_memory.FreePhysical(texture);
        return D3DXXBERR_INVALIDDATA;
    }

    DiffPatchTexture(*texture, static_cast<const uint8_t*>(pSrcData), SrcDataSize);

    *ppTexture = texture;
    return D3DXB_OK;
}

GUEST_FUNCTION_HOOK(sub_82701048, D3DXCreateTextureFromFileInMemoryEx_Impl);
