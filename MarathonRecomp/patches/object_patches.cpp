#include "object_patches.h"
#include <cpu/ppc_context.h>
#include <kernel/memory.h>

static PPCFunc* g_pDestroySwingingObject{};
static PPCFunc* g_pDestroyLinkedObject{};

// An object that hangs on a path tells its path that it is gone. When a stage is left at the wrong moment, for example while the player falls
// to their death in Kingdom Valley, the path is gone already and the game crashes.
static void DestroySwingingObject(PPCContext& ctx, uint8_t* base)
{
    static constexpr uint32_t OWNER = 368;
    static constexpr uint32_t STATE = 428;

    const auto object = ctx.r3.u32;

    if (PPC_LOAD_U32(object + STATE) == 1)
    {
        const auto owner = PPC_LOAD_U32(object + OWNER);

        if (owner == 0 || PPC_LOAD_U32(owner + 8) == 0)
            PPC_STORE_U32(object + STATE, 0);
    }

    g_pDestroySwingingObject(ctx, base);
}

// An object that is linked to another one tells it that it is gone. When a whole stage is left, the other one can be half gone itself, and the
// game stops with "pure virtual function call". Then there is nobody left to tell.
static void DestroyLinkedObject(PPCContext& ctx, uint8_t* base)
{
    static constexpr uint32_t LINK = 88;
    static constexpr uint32_t MESSAGE_RECEIVER = 32;
    static constexpr uint32_t PURE_VIRTUAL_CALL = 0x826DFC48;

    const auto object = ctx.r3.u32;
    const auto link = PPC_LOAD_U32(object + LINK);

    if (link != 0)
    {
        const auto table = PPC_LOAD_U32(link + MESSAGE_RECEIVER);
        const auto isInProgram = table >= 0x82000000 && table < 0x82B00000;

        if (!isInProgram || PPC_LOAD_U32(table + 4) == PURE_VIRTUAL_CALL)
            PPC_STORE_U32(object + LINK, 0);
    }

    g_pDestroyLinkedObject(ctx, base);
}

void InitObjectPatches()
{
    static constexpr uint32_t DESTROY_LINKED_OBJECT = 0x823A7EE0;

    g_pDestroyLinkedObject = g_memory.FindFunction(DESTROY_LINKED_OBJECT);
    g_memory.InsertFunction(DESTROY_LINKED_OBJECT, DestroyLinkedObject);

    static constexpr uint32_t DESTROY_SWINGING_OBJECT = 0x822DA9E8;

    g_pDestroySwingingObject = g_memory.FindFunction(DESTROY_SWINGING_OBJECT);
    g_memory.InsertFunction(DESTROY_SWINGING_OBJECT, DestroySwingingObject);
}
