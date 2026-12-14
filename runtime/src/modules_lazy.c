/*
 * modules_lazy.c - Clean-room module layout table for Divinity: Original Sin 2
 * Definitive Edition Lazy JIT builds.
 * Loads bin/EoCApp.exe and its native Win64 companion DLLs from the user's PC copy.
 */
#ifdef W64_LAZY_JIT
#include "w64_gen.h"

static const uint32_t k_zero_disp = 0;

const w64_modspec_t w64_modspecs[] = {
    { "EoCApp",                   "bin/EoCApp.exe",                       0x140000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "osiris_x64",               "bin/osiris_x64.dll",                   0x180000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "PxFoundation_x64",         "bin/PxFoundation_x64.dll",             0x181000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "PxPvdSDK_x64",             "bin/PxPvdSDK_x64.dll",                 0x182000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "PhysX3Common_x64",         "bin/PhysX3Common_x64.dll",             0x183000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "PhysX3Cooking_x64",        "bin/PhysX3Cooking_x64.dll",            0x184000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "PhysX3CharacterKinematic_x64", "bin/PhysX3CharacterKinematic_x64.dll", 0x185000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "PhysX3_x64",               "bin/PhysX3_x64.dll",                   0x186000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "iggy_w64",                 "bin/iggy_w64.dll",                     0x187000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "iggyperfmon_w64",          "bin/iggyperfmon_w64.dll",              0x188000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "bink2w64",                 "bin/bink2w64.dll",                     0x189000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "SDL2",                     "bin/SDL2.dll",                         0x18A000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "d3dcompiler_47",           "bin/d3dcompiler_47.dll",               0x18B000000ull, NULL, &k_zero_disp, NULL, 0 },
    { "nvToolsExt64_1",           "bin/nvToolsExt64_1.dll",               0x18C000000ull, NULL, &k_zero_disp, NULL, 0 },
};

const int w64_nmodspecs = (int)(sizeof(w64_modspecs) / sizeof(w64_modspecs[0]));
#endif /* W64_LAZY_JIT */
