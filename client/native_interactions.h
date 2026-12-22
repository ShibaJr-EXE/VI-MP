#pragma once

#include <cstddef>
#include <cstdint>

namespace native_interactions {
// Verify game build and function signatures; returns nullptr on success or a short failure reason.
const char* init(uintptr_t image, uint32_t build);

// Set a literal UTF-8 label on a 3D player interaction action handle (class 0xD5CBB7E8).
// Returns nullptr on success, or an error string.
const char* setLabelText(int actionHandle, const char* text, size_t length);

// Insert a literal UTF-8 item into GTA VI's native 3D UI List Menu (_OPEN_LIST_MENU_AT_COORDS).
const char* insertListMenuItem(const char* text, size_t length, bool b1, bool b2, bool b3, int index);

// Read/write the input ID pair (+0x2E8/+0x2EA) on a 3D player interaction action handle.
bool getActionInput(int actionHandle, uint16_t& id1, uint16_t& id2);
const char* setActionInput(int actionHandle, uint16_t id1, uint16_t id2);

// Hide/unhide all built-in player actions matching `nameHash` (+0x24) via flags +0x8C (bits 5 & 28).
// Returns the number of matching pool slots updated (or -1 on error).
int setActionsByNameHidden(uint32_t nameHash, bool hidden);

struct ActionHashRow {
    uint32_t hash;
    int count;
    int hidden;
};

// Enumerate all active non-zero nameHash values currently in CPlayerAction pool.
int listActiveActionHashes(ActionHashRow* out, int cap);

// Hide/unhide ALL built-in player actions across all committed pool pages except whitelisted nameHashes.
int setAllBuiltInActionsHidden(bool hidden, const uint32_t* whitelist, int whitelistCount);
}  // namespace native_interactions
