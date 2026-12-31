#include "remembered_pipelines.h"
#include "guest_shader.h"
#include "vertex_declaration.h"

#include <app.h>
#include <os/process.h>
#include <shader/shader_cache.h>
#include <user/paths.h>

#define MARATHON_RECOMP
#include "../../tools/XenosRecomp/XenosRecomp/shader_common.h"

static constexpr uint32_t FILE_SIGNATURE = 0x504C4F53; // "SOLP"
static constexpr uint32_t FILE_VERSION = 1;

static Mutex g_rememberedMutex;
static ankerl::unordered_dense::set<XXH64_hash_t> g_rememberedHashes;

static std::filesystem::path GetLearnedPath()
{
    return GetUserPath() / "pipelines_learned.bin";
}

// Replaces the pointers by hashes and takes out what depends on the settings.
static PipelineState MakeRecord(const PipelineState& pipelineState)
{
    auto record = pipelineState;
    record.vertexShader = reinterpret_cast<GuestShader*>(pipelineState.vertexShader->shaderCacheEntry->hash);
    record.pixelShader = pipelineState.pixelShader != nullptr ? reinterpret_cast<GuestShader*>(pipelineState.pixelShader->shaderCacheEntry->hash) : nullptr;
    record.vertexDeclaration = reinterpret_cast<GuestVertexDeclaration*>(pipelineState.vertexDeclaration->hash);
    record.sampleCount = RenderSampleCount::COUNT_1;
    record.enableAlphaToCoverage = false;

    if ((record.specConstants & SPEC_CONSTANT_ALPHA_TO_COVERAGE) != 0)
    {
        record.specConstants &= ~SPEC_CONSTANT_ALPHA_TO_COVERAGE;
        record.specConstants |= SPEC_CONSTANT_ALPHA_TEST;
    }

    return record;
}

void RememberPipeline(const PipelineState& pipelineState, double milliseconds)
{
    if (pipelineState.vertexShader == nullptr || pipelineState.vertexShader->shaderCacheEntry == nullptr ||
        pipelineState.vertexDeclaration == nullptr ||
        (pipelineState.pixelShader != nullptr && pipelineState.pixelShader->shaderCacheEntry == nullptr))
    {
        return;
    }

    LOGF("[Pipeline] prepared during {} in {:.1f} ms", AppMarathonRecomp::ms_IsLoading ? "loading" : "play", milliseconds);

    const auto record = MakeRecord(pipelineState);

    std::lock_guard lock(g_rememberedMutex);
    if (!g_rememberedHashes.emplace(XXH3_64bits(&record, sizeof(record))).second)
        return;

    static FILE* s_file = []() -> FILE*
    {
        const auto path = GetLearnedPath();
        std::error_code error;
        const bool isNew = !std::filesystem::exists(path, error) || std::filesystem::file_size(path, error) == 0;

        FILE* file = fopen(path.string().c_str(), "ab");
        if (file != nullptr && isNew)
        {
            const uint32_t header[] = { FILE_SIGNATURE, FILE_VERSION, uint32_t(sizeof(PipelineState)) };
            fwrite(header, sizeof(header), 1, file);
        }

        return file;
    }();

    if (s_file == nullptr)
        return;

    const auto declaration = pipelineState.vertexDeclaration;
    fwrite(&declaration->vertexElementCount, sizeof(uint32_t), 1, s_file);
    fwrite(declaration->vertexElements.get(), sizeof(D3DXBVERTEXELEMENT), declaration->vertexElementCount, s_file);
    fwrite(&record, sizeof(record), 1, s_file);
    fflush(s_file);
}

static void LoadFile(const std::filesystem::path& path, const std::function<void(const PipelineState&)>& prepare)
{
    FILE* file = fopen(path.string().c_str(), "rb");
    if (file == nullptr)
        return;

    uint32_t header[3]{};
    if (fread(header, sizeof(header), 1, file) != 1 || header[0] != FILE_SIGNATURE || header[1] != FILE_VERSION || header[2] != sizeof(PipelineState))
    {
        fclose(file);
        LOGF_WARNING("{} is from a different version, starting over", path.filename().string());

        std::error_code error;
        if (path == GetLearnedPath())
            std::filesystem::remove(path, error);
        return;
    }

    uint32_t prepared = 0, skipped = 0;
    std::vector<D3DXBVERTEXELEMENT> elements;

    for (uint32_t count; fread(&count, sizeof(count), 1, file) == 1 && count > 0 && count <= 64;)
    {
        elements.resize(count);
        PipelineState pipelineState;

        // The last entry can be incomplete if the game was closed while writing it.
        if (fread(elements.data(), sizeof(D3DXBVERTEXELEMENT), count, file) != count || fread(&pipelineState, sizeof(pipelineState), 1, file) != 1)
            break;

        const auto end = elements.back();
        if (end.Stream != 0xFF && end.Type != D3DXBDECLTYPE_UNUSED)
            break;

        const auto vertexShader = reinterpret_cast<XXH64_hash_t>(pipelineState.vertexShader);
        const auto pixelShader = reinterpret_cast<XXH64_hash_t>(pipelineState.pixelShader);

        {
            std::lock_guard lock(g_rememberedMutex);
            g_rememberedHashes.emplace(XXH3_64bits(&pipelineState, sizeof(pipelineState)));
        }

        // The mods may have changed since the entry was written.
        if (!HasShader(vertexShader) || (pixelShader != 0 && !HasShader(pixelShader)))
        {
            ++skipped;
            continue;
        }

        pipelineState.vertexShader = GetOrCreateShader(vertexShader, D3DXBRTYPE_VERTEXSHADER);
        pipelineState.pixelShader = pixelShader != 0 ? GetOrCreateShader(pixelShader, D3DXBRTYPE_PIXELSHADER) : nullptr;
        pipelineState.vertexDeclaration = CreateVertexDeclarationWithoutAddRef(elements.data());

        prepare(pipelineState);
        ++prepared;
    }

    fclose(file);
    LOGF("[Pipeline] {}: {} prepared, {} skipped", path.filename().string(), prepared, skipped);
}

void LoadRememberedPipelines(const std::function<void(const PipelineState&)>& prepare)
{
    LoadFile(os::process::GetExecutableRoot() / "pipelines.bin", prepare);
    LoadFile(GetLearnedPath(), prepare);
}
