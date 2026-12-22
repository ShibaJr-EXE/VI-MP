// Literal UTF-8 labels, input overrides, built-in prompt hiding, and 3D list menu items for GTA VI.
#include "native_interactions.h"
#include "native_blip_names.h"

#include <windows.h>
#include <cstring>

namespace native_interactions {
namespace {

constexpr uint32_t kBuild = 1794606036u;
constexpr uintptr_t kLock        = 0x4B40;
constexpr uintptr_t kUnlock      = 0x4D9DAB0;
constexpr uintptr_t kGuard       = 0xAAD44E0;
constexpr uintptr_t kApplyText   = 0x20F48D0;
constexpr uintptr_t kActionPool  = 0xA9B3F48;
constexpr uintptr_t kListMgrRoot = 0x4EC8B40;
constexpr uintptr_t kListMgrGet  = 0x4C2BA0;
constexpr uintptr_t kListInsert  = 0x225E620;

uintptr_t g_base = 0;

template <size_t N>
bool matches(uintptr_t image, uintptr_t offset, const char (&bytes)[N]) {
    __try {
        return !memcmp(reinterpret_cast<const void*>(image + offset), bytes, N - 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const char* submitLabel(int actionHandle, const char* text) {
    using Lock  = void (*)(void*);
    using Apply = void (*)(int, const char*);
    void* guard = reinterpret_cast<void*>(g_base + kGuard);
    __try {
        reinterpret_cast<Lock>(g_base + kLock)(guard);
        __try {
            reinterpret_cast<Apply>(g_base + kApplyText)(actionHandle, text);
        } __finally {
            reinterpret_cast<Lock>(g_base + kUnlock)(guard);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_base = 0;
        return "game_fault";
    }
    return nullptr;
}

const char* insertListItemRaw(const char* text, bool b1, bool b2, bool b3, int index) {
    using Lock    = void (*)(void*);
    using MgrRoot = void* (*)();
    using MgrGet  = void* (*)(void*);
    using Insert  = void (*)(void*, const char*, uint8_t, uint8_t, uint8_t, int);
    void* guard = reinterpret_cast<void*>(g_base + kGuard);
    __try {
        reinterpret_cast<Lock>(g_base + kLock)(guard);
        __try {
            void* root = reinterpret_cast<MgrRoot>(g_base + kListMgrRoot)();
            void* mgr  = reinterpret_cast<MgrGet>(g_base + kListMgrGet)(root);
            if (!mgr) return "no_list_mgr";
            reinterpret_cast<Insert>(g_base + kListInsert)(
                mgr, text, b1 ? 1 : 0, b2 ? 1 : 0, b3 ? 1 : 0, index);
        } __finally {
            reinterpret_cast<Lock>(g_base + kUnlock)(guard);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "game_fault";
    }
    return nullptr;
}

uint8_t* findActionSlotRaw(int actionHandle) {
    uint8_t* pool = *reinterpret_cast<uint8_t**>(g_base + kActionPool);
    if (!pool) return nullptr;
    uint8_t* items = *reinterpret_cast<uint8_t**>(pool + 0x0);
    uint32_t stride = *reinterpret_cast<const uint32_t*>(pool + 0x8);
    uint32_t maxN = *reinterpret_cast<const uint32_t*>(pool + 0xC);
    if (!items || stride < 0x300 || stride > 0x2000 || maxN == 0 || maxN > 32768) return nullptr;
    for (uint32_t i = 0; i < maxN; ++i) {
        uint8_t* a = items + static_cast<size_t>(i) * stride;
        if (*reinterpret_cast<const int*>(a + 0x248) == actionHandle) return a;
    }
    return nullptr;
}

bool getActionInputRaw(int actionHandle, uint16_t& id1, uint16_t& id2) {
    __try {
        uint8_t* a = findActionSlotRaw(actionHandle);
        if (!a) return false;
        id1 = *reinterpret_cast<const uint16_t*>(a + 0x2E8);
        id2 = *reinterpret_cast<const uint16_t*>(a + 0x2EA);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const char* setActionInputRaw(int actionHandle, uint16_t id1, uint16_t id2) {
    using Lock = void (*)(void*);
    void* guard = reinterpret_cast<void*>(g_base + kGuard);
    __try {
        reinterpret_cast<Lock>(g_base + kLock)(guard);
        __try {
            uint8_t* a = findActionSlotRaw(actionHandle);
            if (!a) return "not_found";
            *reinterpret_cast<uint16_t*>(a + 0x2E8) = id1;
            *reinterpret_cast<uint16_t*>(a + 0x2EA) = id2;
        } __finally {
            reinterpret_cast<Lock>(g_base + kUnlock)(guard);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "game_fault";
    }
    return nullptr;
}

int setActionsByNameHiddenRaw(uint32_t nameHash, bool hidden) {
    using Lock = void (*)(void*);
    constexpr uint32_t kHideBits = (1u << 5) | (1u << 28);  // _INHIBIT_INTERACTION | _SET_PLAYER_ACTION_PAUSED
    void* guard = reinterpret_cast<void*>(g_base + kGuard);
    int updated = 0;
    __try {
        reinterpret_cast<Lock>(g_base + kLock)(guard);
        __try {
            uint8_t* pool = *reinterpret_cast<uint8_t**>(g_base + kActionPool);
            if (!pool) return 0;
            uint8_t* items = *reinterpret_cast<uint8_t**>(pool + 0x0);
            uint32_t stride = *reinterpret_cast<const uint32_t*>(pool + 0x8);
            uint32_t maxN = *reinterpret_cast<const uint32_t*>(pool + 0xC);
            if (!items || stride < 0x300 || stride > 0x2000 || maxN == 0 || maxN > 32768) return 0;
            MEMORY_BASIC_INFORMATION mem{};
            if (!VirtualQuery(items, &mem, sizeof mem) || mem.State != MEM_COMMIT) return 0;
            uintptr_t committed = (reinterpret_cast<uintptr_t>(mem.BaseAddress) + mem.RegionSize - reinterpret_cast<uintptr_t>(items)) / stride;
            if (committed < maxN) maxN = static_cast<uint32_t>(committed);
            for (uint32_t i = 0; i < maxN; ++i) {
                uint8_t* a = items + static_cast<size_t>(i) * stride;
                if (*reinterpret_cast<const uint32_t*>(a + 0x24) == nameHash) {
                    uint32_t& flags = *reinterpret_cast<uint32_t*>(a + 0x8C);
                    if (hidden) flags |= kHideBits;
                    else        flags &= ~kHideBits;
                    ++updated;
                }
            }
        } __finally {
            reinterpret_cast<Lock>(g_base + kUnlock)(guard);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
    return updated;
}

struct RawActionSlot {
    uint32_t hash;
    bool hidden;
};

int collectActionSlotsRaw(RawActionSlot* out, int cap) {
    using Lock = void (*)(void*);
    constexpr uint32_t kHideBits = (1u << 5) | (1u << 28);
    void* guard = reinterpret_cast<void*>(g_base + kGuard);
    int n = 0;
    __try {
        reinterpret_cast<Lock>(g_base + kLock)(guard);
        __try {
            uint8_t* pool = *reinterpret_cast<uint8_t**>(g_base + kActionPool);
            if (!pool) return 0;
            uint8_t* items = *reinterpret_cast<uint8_t**>(pool + 0x0);
            uint32_t stride = *reinterpret_cast<const uint32_t*>(pool + 0x8);
            uint32_t maxN = *reinterpret_cast<const uint32_t*>(pool + 0xC);
            if (!items || stride < 0x300 || stride > 0x2000 || maxN == 0 || maxN > 32768) return 0;
            MEMORY_BASIC_INFORMATION mem{};
            if (!VirtualQuery(items, &mem, sizeof mem) || mem.State != MEM_COMMIT) return 0;
            uintptr_t committed = (reinterpret_cast<uintptr_t>(mem.BaseAddress) + mem.RegionSize - reinterpret_cast<uintptr_t>(items)) / stride;
            if (committed < maxN) maxN = static_cast<uint32_t>(committed);
            for (uint32_t i = 0; i < maxN && n < cap; ++i) {
                uint8_t* a = items + static_cast<size_t>(i) * stride;
                uint32_t h = *reinterpret_cast<const uint32_t*>(a + 0x24);
                if (h == 0) continue;
                uint32_t flags = *reinterpret_cast<const uint32_t*>(a + 0x8C);
                out[n++] = {h, (flags & kHideBits) == kHideBits};
            }
        } __finally {
            reinterpret_cast<Lock>(g_base + kUnlock)(guard);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
    return n;
}

int setAllBuiltInActionsHiddenRaw(bool hidden, const uint32_t* wl, int wlCount) {
    using Lock = void (*)(void*);
    constexpr uint32_t kHideBits = (1u << 5) | (1u << 28);
    void* guard = reinterpret_cast<void*>(g_base + kGuard);
    int updated = 0;
    __try {
        reinterpret_cast<Lock>(g_base + kLock)(guard);
        __try {
            uint8_t* pool = *reinterpret_cast<uint8_t**>(g_base + kActionPool);
            if (!pool) return 0;
            uint8_t* items = *reinterpret_cast<uint8_t**>(pool + 0x0);
            uint32_t stride = *reinterpret_cast<const uint32_t*>(pool + 0x8);
            uint32_t maxN = *reinterpret_cast<const uint32_t*>(pool + 0xC);
            if (!items || stride < 0x300 || stride > 0x2000 || maxN == 0 || maxN > 32768) return 0;
            uintptr_t baseAddr = reinterpret_cast<uintptr_t>(items);
            uintptr_t endAddr = baseAddr + static_cast<size_t>(maxN) * stride;
            uintptr_t cur = baseAddr;
            while (cur < endAddr) {
                MEMORY_BASIC_INFORMATION mem{};
                if (!VirtualQuery(reinterpret_cast<const void*>(cur), &mem, sizeof mem) || mem.RegionSize == 0) break;
                uintptr_t regEnd = reinterpret_cast<uintptr_t>(mem.BaseAddress) + mem.RegionSize;
                if (regEnd > endAddr) regEnd = endAddr;
                if (mem.State == MEM_COMMIT && (mem.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE))) {
                    size_t i0 = (cur - baseAddr + stride - 1) / stride;
                    size_t i1 = (regEnd - baseAddr) / stride;
                    for (size_t i = i0; i < i1 && i < maxN; ++i) {
                        uint8_t* a = items + i * stride;
                        // Skip unused slots (vtable pointer at +0x00 is null)
                        if (*reinterpret_cast<const uintptr_t*>(a) == 0) continue;
                        uint32_t h = *reinterpret_cast<const uint32_t*>(a + 0x24);
                        bool keep = false;
                        for (int k = 0; k < wlCount; ++k) {
                            if (wl[k] == h) { keep = true; break; }
                        }
                        if (keep) continue;
                        uint32_t& flags = *reinterpret_cast<uint32_t*>(a + 0x8C);
                        bool isHidden = (flags & kHideBits) == kHideBits;
                        if (hidden && !isHidden) { flags |= kHideBits; ++updated; }
                        else if (!hidden && isHidden) { flags &= ~kHideBits; ++updated; }
                    }
                }
                cur = regEnd;
            }
        } __finally {
            reinterpret_cast<Lock>(g_base + kUnlock)(guard);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
    return updated;
}

}  // namespace

const char* init(uintptr_t image, uint32_t build) {
    g_base = 0;
    if (!image || build != kBuild) return "unsupported game build";
    if (!matches(image, kLock,       "\x41\x57\x41\x56\x56\x57\x55\x53\x48\x83\xEC\x28")) return "lock at 0x4B40";
    if (!matches(image, kUnlock,     "\x48\x8B\x01\xFF\x49\x10\x75\x2A\x49\xB8"))         return "unlock at 0x4D9DAB0";
    if (!matches(image, kApplyText,  "\x41\x56\x56\x57\x53\x48\x83\xEC\x38\x48\x89\xD3")) return "applyText at 0x20F48D0";
    if (!matches(image, kListMgrGet, "\x48\x8B\x05\x41\x5F\x03\x07\xC3"))                 return "listMgrGet at 0x4C2BA0";
    if (!matches(image, kListInsert, "\x41\x57\x41\x56\x41\x54\x56\x57\x55\x53\x48\x83")) return "listInsert at 0x225E620";
    g_base = image;
    return nullptr;
}

const char* setLabelText(int actionHandle, const char* text, size_t length) {
    if (actionHandle <= 0) return "invalid_handle";
    if (!native_blip_names::validText(text, length)) return "invalid_text";
    if (!g_base) return "unsupported";
    char buf[65] = {};
    memcpy(buf, text, length);
    return submitLabel(actionHandle, buf);
}

const char* insertListMenuItem(const char* text, size_t length, bool b1, bool b2, bool b3, int index) {
    if (!native_blip_names::validText(text, length)) return "invalid_text";
    if (!g_base) return "unsupported";
    char buf[65] = {};
    memcpy(buf, text, length);
    return insertListItemRaw(buf, b1, b2, b3, index);
}

bool getActionInput(int actionHandle, uint16_t& id1, uint16_t& id2) {
    if (actionHandle <= 0 || !g_base) return false;
    return getActionInputRaw(actionHandle, id1, id2);
}

const char* setActionInput(int actionHandle, uint16_t id1, uint16_t id2) {
    if (actionHandle <= 0) return "invalid_handle";
    if (!g_base) return "unsupported";
    return setActionInputRaw(actionHandle, id1, id2);
}

int setActionsByNameHidden(uint32_t nameHash, bool hidden) {
    if (nameHash == 0 || !g_base) return -1;
    return setActionsByNameHiddenRaw(nameHash, hidden);
}

int listActiveActionHashes(ActionHashRow* out, int cap) {
    if (!out || cap <= 0 || !g_base) return -1;
    static RawActionSlot raw[4096];
    int n = collectActionSlotsRaw(raw, 4096);
    if (n <= 0) return n;
    int unique = 0;
    for (int i = 0; i < n; ++i) {
        int found = -1;
        for (int j = 0; j < unique; ++j) {
            if (out[j].hash == raw[i].hash) { found = j; break; }
        }
        if (found >= 0) {
            ++out[found].count;
            if (raw[i].hidden) ++out[found].hidden;
        } else if (unique < cap) {
            out[unique++] = {raw[i].hash, 1, raw[i].hidden ? 1 : 0};
        }
    }
    return unique;
}

int setAllBuiltInActionsHidden(bool hidden, const uint32_t* whitelist, int whitelistCount) {
    if (!g_base) return -1;
    return setAllBuiltInActionsHiddenRaw(hidden, whitelist, whitelistCount);
}

}  // namespace native_interactions
