// sadcat_scriptbuffer - Copyright (c) 2026 sadcat
// Licensed under the PolyForm Noncommercial License 1.0.0 (see LICENSE).
//
// Raise the per-module script static buffer (Game, World, Mission) in a loaded
// DayZ executable image. Shared by the proxy hid.dll
// (dllmain.cpp) and the offline test (test_patch.cpp).
//
// The engine's script loader builds the modules with literal sizes passed as
// the 5th argument of one helper (see docs/guides/script-static-memory-limit.md):
//
//   C7 44 24 20 <imm32>        mov dword ptr [rsp+20h], imm32   ; buffer size
//   4C|4D 8B C8..CF            mov r9, reg
//   4C 8D 45 xx                lea r8, [rbp+disp8]
//   48 8B 15 xx xx xx xx       mov rdx, [rip+disp32]
//   E8 rel32                   call <create module>
//
// 1.30 has exactly one call target with four such sites in a row: GameLib
// (0x200000) then Game, World, Mission (0x2000000 each). Anything else (zero
// or several matching groups) means the build changed: patch nothing.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdio.h>

namespace sbp {

const uint32_t kGameLibSize = 0x200000;
const uint32_t kModuleSize = 0x2000000;  // 32 MiB, the vanilla cap
const int kSiteLen = 27;
const size_t kGroupSpan = 0x200;

struct Site {
    uint8_t* at;      // start of the mov instruction
    uint32_t imm;
    uint8_t* target;  // call target
};

inline bool MatchSite(uint8_t* p, Site* out) {
    if (p[0] != 0xC7 || p[1] != 0x44 || p[2] != 0x24 || p[3] != 0x20) return false;
    if ((p[8] != 0x4C && p[8] != 0x4D) || p[9] != 0x8B || p[10] < 0xC8 || p[10] > 0xCF) return false;
    if (p[11] != 0x4C || p[12] != 0x8D || p[13] != 0x45) return false;
    if (p[15] != 0x48 || p[16] != 0x8B || p[17] != 0x15) return false;
    if (p[22] != 0xE8) return false;
    uint32_t imm;
    int32_t rel;
    memcpy(&imm, p + 4, 4);
    memcpy(&rel, p + 23, 4);
    out->at = p;
    out->imm = imm;
    out->target = p + kSiteLen + rel;
    return true;
}

// Finds the three module-size immediates. Returns the number of groups found;
// sites[] is filled only when exactly one group exists.
inline int FindModuleSizeSites(HMODULE mod, uint32_t** sites) {
    uint8_t* base = (uint8_t*)mod;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    int groups = 0;
    for (WORD s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++sec) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        uint8_t* begin = base + sec->VirtualAddress;
        size_t size = sec->Misc.VirtualSize;
        if (size < kSiteLen) continue;
        uint8_t* end = begin + size - kSiteLen;
        for (uint8_t* p = begin; p <= end; ++p) {
            Site lib;
            if (!MatchSite(p, &lib) || lib.imm != kGameLibSize) continue;
            uint32_t* found[3];
            int n = 0;
            bool extra = false;
            uint8_t* stop = (p + kGroupSpan < end) ? p + kGroupSpan : end;
            for (uint8_t* q = p + kSiteLen; q <= stop; ++q) {
                Site s2;
                if (!MatchSite(q, &s2) || s2.target != lib.target) continue;
                if (s2.imm != kModuleSize || n == 3) { extra = true; break; }
                found[n++] = (uint32_t*)(q + 4);
                q += kSiteLen - 1;
            }
            if (n == 3 && !extra) {
                if (++groups == 1)
                    for (int i = 0; i < 3; ++i) sites[i] = found[i];
            }
        }
    }
    return groups;
}

// Writes newSize into the three immediates. Returns true on success and puts a
// one-line result in msg either way.
inline bool PatchModuleSizes(HMODULE mod, uint32_t newSize, char* msg, size_t msgLen) {
    uint32_t* sites[3] = {0, 0, 0};
    int groups = FindModuleSizeSites(mod, sites);
    if (groups != 1) {
        _snprintf_s(msg, msgLen, _TRUNCATE,
                    "signature matched %d loader groups (need exactly 1): unknown build, nothing patched", groups);
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        DWORD old;
        if (!VirtualProtect(sites[i], 4, PAGE_EXECUTE_READWRITE, &old)) {
            _snprintf_s(msg, msgLen, _TRUNCATE, "VirtualProtect failed (%lu) at site %d", GetLastError(), i);
            return false;  // earlier sites may already be raised; that is still safe
        }
        *sites[i] = newSize;
        VirtualProtect(sites[i], 4, old, &old);
    }
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);
    uint8_t* base = (uint8_t*)mod;
    _snprintf_s(msg, msgLen, _TRUNCATE,
                "Game/World/Mission static buffers 0x%X -> 0x%X (%u MiB) at RVA 0x%llX, 0x%llX, 0x%llX",
                kModuleSize, newSize, newSize >> 20,
                (unsigned long long)((uint8_t*)sites[0] - base), (unsigned long long)((uint8_t*)sites[1] - base),
                (unsigned long long)((uint8_t*)sites[2] - base));
    return true;
}

}  // namespace sbp
