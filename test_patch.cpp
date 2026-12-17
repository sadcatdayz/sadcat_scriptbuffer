// sadcat_scriptbuffer - Copyright (c) 2026 sadcat
// Licensed under the PolyForm Noncommercial License 1.0.0 (see LICENSE).
//
// Offline test: map a DayZ exe as an image (no code runs, no game starts), run
// the same scan + patch the proxy hid.dll uses, and check the three immediates.
//   test_patch.exe <path to DayZServer_x64.exe or DayZ_x64.exe> [MiB]
#include "patch.h"

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) {
        fwprintf(stderr, L"usage: test_patch <exe> [MiB]\n");
        return 2;
    }
    uint32_t mb = argc > 2 ? (uint32_t)_wtoi(argv[2]) : 64;
    HMODULE mod = LoadLibraryExW(argv[1], NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!mod) {
        fwprintf(stderr, L"cannot map %s (%lu)\n", argv[1], GetLastError());
        return 2;
    }
    uint32_t* sites[3] = {0, 0, 0};
    int groups = sbp::FindModuleSizeSites(mod, sites);
    char msg[512];
    bool ok = sbp::PatchModuleSizes(mod, mb << 20, msg, sizeof(msg));
    printf("groups=%d %s: %s\n", groups, ok ? "PATCHED" : "FAILED", msg);
    if (ok) {
        for (int i = 0; i < 3; ++i) {
            if (*sites[i] != (mb << 20)) {
                printf("site %d not written\n", i);
                return 1;
            }
        }
        printf("verified: all three immediates read back 0x%X\n", mb << 20);
    }
    return ok ? 0 : 1;
}
