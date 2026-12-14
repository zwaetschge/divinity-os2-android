/*
 * dos2_compat.c - Win64 compatibility exports for Divinity: Original Sin 2
 * Definitive Edition (Divinity Engine 3.0, Win64 D3D11).
 */
#define _GNU_SOURCE
#include "w64.h"
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- MSVCP140 timing helpers ---- */
static void msvcp_Query_perf_frequency_(CPU *c)
{
    RET(10000000ull); /* 10 MHz, matches QueryPerformanceFrequency */
}

static void msvcp_Query_perf_counter_(CPU *c)
{
    RET(w64_now_ns() / 100ull);
}

static void msvcp_Xtime_get_ticks_(CPU *c)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    /* 100ns ticks since Unix epoch (matches MSVC std::chrono::_Xtime_get_ticks) */
    uint64_t ticks = (uint64_t)ts.tv_sec * 10000000ull + (uint64_t)ts.tv_nsec / 100ull;
    RET(ticks);
}

static void msvcp_Random_device_(CPU *c)
{
    static uint64_t s = 0x9e3779b97f4a7c15ull;
    s ^= w64_now_ns();
    s ^= s >> 12; s ^= s << 25; s ^= s >> 27;
    RET((uint32_t)((s * 0x2545F4914F6CDD1Dull) >> 32));
}

static void k32_SetThreadIdealProcessorEx_(CPU *c) { RET(1); }
static void k32_Process32First_(CPU *c) { RET(0); }
static void k32_K32GetModuleBaseNameA_(CPU *c)
{
    static const char *nm = "EoCApp.exe";
    char *dst = (char *)AP(2);
    uint32_t sz = AU(3);
    size_t len = strlen(nm);
    if (dst && sz > 0) {
        if (len >= sz) len = sz - 1;
        memcpy(dst, nm, len);
        dst[len] = 0;
        RET((uint32_t)len);
    }
    RET(0);
}
static void crt_wsetlocale_(CPU *c)
{
    static uint16_t loc_c[] = { 'C', 0 };
    RET((uint64_t)(uintptr_t)loc_c);
}
static void crt_setmbcp_(CPU *c) { RET(0); }
static void crt_get_current_locale_(CPU *c)
{
    static uint64_t dummy_loc[4] = {0};
    RET((uint64_t)(uintptr_t)dummy_loc);
}
static void crt_mbstowcs_(CPU *c)
{
    uint16_t *dst = (uint16_t *)AP(0);
    const char *src = AS(1);
    size_t maxc = (size_t)A(2);
    if (!src) RET(0);
    int need = utf8_to_w16(src, NULL, 0);
    if (!dst) RET((size_t)(need > 0 ? need - 1 : 0));
    if (maxc == 0) RET(0);
    size_t written = 0;
    const unsigned char *p = (const unsigned char *)src;
    while (*p && written < maxc) {
        uint32_t u = *p++;
        if (u >= 0xF0 && p[0] && p[1] && p[2]) { u = ((u & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
        else if (u >= 0xE0 && p[0] && p[1]) { u = ((u & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
        else if (u >= 0xC0 && p[0]) { u = ((u & 31) << 6) | (p[0] & 63); p += 1; }
        dst[written++] = (uint16_t)(u <= 0xFFFF ? u : '?');
    }
    if (written < maxc) dst[written] = 0;
    RET(written);
}
static __thread char *t_strtok_save = NULL;
static void crt_strtok_(CPU *c)
{
    char *s = (char *)AP(0);
    const char *delim = AS(1);
    if (!delim) RET(0);
    char *r = strtok_r(s, delim, &t_strtok_save);
    RET((uint64_t)(uintptr_t)r);
}
static void crt_itoa_(CPU *c)
{
    int val = AI(0);
    char *buf = (char *)AP(1);
    int radix = AI(2);
    if (!buf) RET(0);
    if (radix == 16) snprintf(buf, 64, "%x", (unsigned int)val);
    else if (radix == 8) snprintf(buf, 64, "%o", (unsigned int)val);
    else snprintf(buf, 64, "%d", val);
    RET((uint64_t)(uintptr_t)buf);
}
static void crt_fdtest_(CPU *c)
{
    const float *pf = (const float *)AP(0);
    float f = pf ? *pf : 0.0f;
    int cls = fpclassify(f);
    /* MSVC _FPCLASS / _fdtest return codes: FP_NAN=2, FP_INFINITE=1, FP_ZERO=0, FP_NORMAL=-1, FP_SUBNORMAL=-2 */
    int r = -1;
    if (cls == FP_NAN) r = 2;
    else if (cls == FP_INFINITE) r = 1;
    else if (cls == FP_ZERO) r = 0;
    else if (cls == FP_SUBNORMAL) r = -2;
    RET((uint16_t)r);
}
static void crt_dtest_(CPU *c)
{
    const double *pd = (const double *)AP(0);
    double d = pd ? *pd : 0.0;
    int cls = fpclassify(d);
    int r = -1;
    if (cls == FP_NAN) r = 2;
    else if (cls == FP_INFINITE) r = 1;
    else if (cls == FP_ZERO) r = 0;
    else if (cls == FP_SUBNORMAL) r = -2;
    RET((uint16_t)r);
}
static void gdi_CreateDCW_(CPU *c) { RET(0xDC01ull); }
static void gdi_CreateDIBSection_(CPU *c)
{
    /* HBITMAP CreateDIBSection(HDC, const BITMAPINFO *pbmi, UINT usage, void **ppvBits, HANDLE, DWORD) */
    const uint8_t *bmi = (const uint8_t *)AP(1);
    uint64_t ppv = A(3);
    int32_t w = 64, h = 64;
    uint16_t bpp = 32;
    if (bmi) {
        memcpy(&w, bmi + 4, 4);
        memcpy(&h, bmi + 8, 4);
        memcpy(&bpp, bmi + 14, 2);
        if (w < 0) w = -w;
        if (h < 0) h = -h;
        if (w <= 0 || w > 4096) w = 64;
        if (h <= 0 || h > 4096) h = 64;
        if (bpp == 0) bpp = 32;
    }
    size_t bytes = (size_t)w * (size_t)h * (size_t)((bpp + 7) / 8);
    if (bytes < 4096) bytes = 4096;
    void *bits = calloc(1, bytes);
    if (ppv) wr64(ppv, (uint64_t)(uintptr_t)bits);
    /* Return bits pointer as HBITMAP (freed or ignored on DeleteObject) */
    RET((uint64_t)(uintptr_t)bits);
}
static void gdi_CreateBitmap_(CPU *c)
{
    void *p = calloc(1, 64);
    RET((uint64_t)(uintptr_t)p);
}
static void gdi_DeleteObject_(CPU *c) { RET(1); }
static void gdi_CreateCompatibleDC_(CPU *c) { RET(0xDC02ull); }
static void gdi_DeleteDC_(CPU *c) { RET(1); }
static void gdi_SelectObject_(CPU *c) { RET(A(1)); }
static void shell_ExtractIconExW_(CPU *c) { RET(0); }
static void user_GetMenu_(CPU *c) { RET(0); }
static void user_CreateIconIndirect_(CPU *c) { RET(0x1C01ull); }
static void user_GetIconInfo_(CPU *c)
{
    uint64_t p = A(1);
    if (p) memset((void *)(uintptr_t)p, 0, 32);
    RET(0);
}
static void k32_FreeResource_(CPU *c) { RET(0); }
static void advapi_no_more_items_(CPU *c) { RET(259u); } /* ERROR_NO_MORE_ITEMS */
static void msvcrt_vsnprintf_(CPU *c)
{
    /* int _vsnprintf(char *buf, size_t count, const char *fmt, va_list ap) */
    char *buf = (char *)AP(0);
    size_t cap = (size_t)A(1);
    const char *fmt = AS(2);
    w64_va va = { NULL, 0, A(3) };
    if (!fmt) RET(-1);
    int n = w64_vformat(buf, cap, fmt, &va);
    if (buf && cap > 0 && (size_t)n >= cap) buf[cap - 1] = 0;
    RET((uint32_t)n);
}
static void msvcrt_snprintf_(CPU *c)
{
    /* int _snprintf(char *buf, size_t count, const char *fmt, ...) */
    char *buf = (char *)AP(0);
    size_t cap = (size_t)A(1);
    const char *fmt = AS(2);
    w64_va va = { c, 3, 0 };
    if (!fmt) RET(-1);
    int n = w64_vformat(buf, cap, fmt, &va);
    if (buf && cap > 0 && (size_t)n >= cap) buf[cap - 1] = 0;
    RET((uint32_t)n);
}
static void comctl_SetWindowSubclass_(CPU *c) { RET(0); } /* decline subclassing so SDL2 uses standard WndProc */
static void comctl_DefSubclassProc_(CPU *c)
{
    w64_fn dwp = w64_find("user32.dll", "DefWindowProcW");
    if (dwp) { dwp(c); return; }
    RET(0);
}

/* ---- VCRUNTIME140 helpers ---- */
static void vcrt_InitializeCriticalSectionEx_(CPU *c)
{
    uint64_t cs = A(0);
    if (cs) memset((void *)(uintptr_t)cs, 0, 40);
    w64_fn init_cs = w64_find("kernel32.dll", "InitializeCriticalSectionEx");
    if (init_cs) {
        init_cs(c);
        return;
    }
    RET(1);
}

static void vcrt_std_type_info_destroy_list_(CPU *c)
{
    RETV();
}

/* ---- KERNEL32 helpers ---- */
static void k32_SetHandleCount_(CPU *c)
{
    RET(AU(0));
}

static void k32_GetWindowsDirectoryA_(CPU *c)
{
    static const char *win = "C:\\Windows";
    char *dst = (char *)AP(0);
    uint32_t sz = AU(1);
    size_t len = strlen(win);
    if (dst && sz > len) {
        memcpy(dst, win, len + 1);
        RET((uint32_t)len);
    }
    RET((uint32_t)(len + 1));
}

static void k32_GetWindowsDirectoryW_(CPU *c)
{
    static const char *win = "C:\\Windows";
    uint16_t *dst = (uint16_t *)AP(0);
    uint32_t sz = AU(1);
    int need = utf8_to_w16(win, NULL, 0);
    if (dst && sz >= (uint32_t)need) {
        utf8_to_w16(win, dst, (int)sz);
        RET((uint32_t)(need - 1));
    }
    RET((uint32_t)need);
}

/* ---- VCOMP140.dll (MSVC OpenMP single-thread serial execution) ---- */
static void vcomp_fork_(CPU *c)
{
    /* void _vcomp_fork(int ifval, int nargs, void (*wrapper)(...), ...) */
    int nargs = AI(1);
    uint64_t fn = A(2);
    if (!fn) RETV();
    if (nargs < 0) nargs = 0;
    if (nargs > 16) nargs = 16;
    uint64_t args[16];
    for (int i = 0; i < nargs; i++) {
        args[i] = w64_arg(c, 3 + i);
    }
    w64_callv(c, fn, nargs, args, 0);
    RETV();
}

static void vcomp_for_static_simple_init_(CPU *c)
{
    /* void _vcomp_for_static_simple_init(unsigned first, unsigned last, int step, int inc, unsigned *begin, unsigned *end) */
    uint32_t first = AU(0);
    uint32_t last = AU(1);
    uint64_t p_begin = w64_arg(c, 4);
    uint64_t p_end = w64_arg(c, 5);
    if (p_begin) wr32(p_begin, first);
    if (p_end) wr32(p_end, last);
    RETV();
}

static void vcomp_for_static_end_(CPU *c)
{
    RETV();
}

static void vcomp_get_num_threads_(CPU *c) { RET(1); }
static void vcomp_get_thread_num_(CPU *c) { RET(0); }
static void vcomp_noop_(CPU *c) { RETV(); }

/* ---- MSVCRT.dll (used by d3dcompiler_47.dll) ---- */
static void msvcrt_op_new_(CPU *c)
{
    size_t sz = (size_t)A(0);
    void *p = malloc(sz ? sz : 1);
    RET((uint64_t)(uintptr_t)p);
}
static void msvcrt_op_del_(CPU *c)
{
    free(AP(0));
    RETV();
}
static void msvcrt_controlfp_(CPU *c) { RET(0); }
static void msvcrt_controlfp_s_(CPU *c) { if (A(0)) wr32(A(0), 0); RET(0); }
static void msvcrt_clearfp_(CPU *c) { RET(0); }
static void msvcrt_dllonexit_(CPU *c)
{
    /* _onexit_t __dllonexit(_onexit_t fn, _PVFV **pbegin, _PVFV **pend) */
    RET(A(0));
}

/* ---- WS2_32 missing ordinals (#12 inet_ntoa, #52 gethostbyname) ---- */
static void ws2_inet_ntoa_(CPU *c)
{
    static __thread char buf[32];
    uint32_t ip = AU(0); /* struct in_addr in network byte order */
    snprintf(buf, sizeof buf, "%u.%u.%u.%u",
             ip & 0xFFu, (ip >> 8) & 0xFFu, (ip >> 16) & 0xFFu, (ip >> 24) & 0xFFu);
    RET((uint64_t)(uintptr_t)buf);
}

typedef struct {
    char *h_name;
    char **h_aliases;
    int16_t h_addrtype;
    int16_t h_length;
    char **h_addr_list;
} win_hostent_t;

static void ws2_gethostbyname_(CPU *c)
{
    static __thread win_hostent_t he;
    static __thread char hname[128];
    static __thread uint32_t addr_ipv4;
    static __thread char *aliases[1];
    static __thread char *addrs[2];
    const char *nm = (const char *)AP(0);
    snprintf(hname, sizeof hname, "%s", (nm && *nm) ? nm : "localhost");
    addr_ipv4 = 0x0100007Fu; /* 127.0.0.1 in network byte order */
    aliases[0] = NULL;
    addrs[0] = (char *)&addr_ipv4;
    addrs[1] = NULL;
    he.h_name = hname;
    he.h_aliases = aliases;
    he.h_addrtype = 2; /* AF_INET */
    he.h_length = 4;
    he.h_addr_list = addrs;
    RET((uint64_t)(uintptr_t)&he);
}

/* ---- CRT _strtoui64 / _strtoi64 ---- */
static void crt_strtoui64_(CPU *c)
{
    const char *s = (const char *)AP(0);
    uint64_t endptr_va = A(1);
    int base = AI(2);
    char *end = NULL;
    unsigned long long v = s ? strtoull(s, &end, base) : 0ull;
    if (endptr_va) wr64(endptr_va, (uint64_t)(uintptr_t)end);
    RET((uint64_t)v);
}

static void crt_strtoi64_(CPU *c)
{
    const char *s = (const char *)AP(0);
    uint64_t endptr_va = A(1);
    int base = AI(2);
    char *end = NULL;
    long long v = s ? strtoll(s, &end, base) : 0ll;
    if (endptr_va) wr64(endptr_va, (uint64_t)(uintptr_t)end);
    RET((uint64_t)v);
}

static void crt_strtof_(CPU *c)
{
    const char *s = (const char *)AP(0);
    uint64_t endptr_va = A(1);
    char *end = NULL;
    float v = s ? strtof(s, &end) : 0.0f;
    if (endptr_va) wr64(endptr_va, (uint64_t)(uintptr_t)end);
    RETF(v);
}

static void crt_strtime_(CPU *c)
{
    char *dst = (char *)AP(0);
    if (dst) {
        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        snprintf(dst, 9, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    }
    RET(A(0));
}

static void crt_strdate_(CPU *c)
{
    char *dst = (char *)AP(0);
    if (dst) {
        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        snprintf(dst, 9, "%02d/%02d/%02d", tm.tm_mon + 1, tm.tm_mday, tm.tm_year % 100);
    }
    RET(A(0));
}

static void crt_bsearch_s_(CPU *c)
{
    /* void *bsearch_s(const void *key, const void *base, size_t num, size_t size,
     *                 int (*compare)(void *ctx, const void *k, const void *e), void *ctx) */
    uint64_t key = A(0), base = A(1), num = A(2), sz = A(3);
    uint64_t cmp = w64_arg(c, 4), ctx = w64_arg(c, 5);
    if (!key || !base || !num || !sz || !cmp) RET(0);
    size_t lo = 0, hi = (size_t)num;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        uint64_t elem = base + (uint64_t)mid * sz;
        int32_t r = (int32_t)w64_call(c, cmp, 3, ctx, key, elem);
        if (r == 0) RET(elem);
        if (r < 0) hi = mid;
        else lo = mid + 1;
    }
    RET(0);
}

/* ---- MSVCP140 exception_ptr minimal null-safe helpers ---- */
static void msvcp_exc_create_(CPU *c)
{
    if (A(0)) memset(AP(0), 0, 16);
    RETV();
}
static void msvcp_exc_copy_(CPU *c)
{
    if (A(0) && A(1)) memcpy(AP(0), AP(1), 16);
    else if (A(0)) memset(AP(0), 0, 16);
    RETV();
}
static void msvcp_exc_to_bool_(CPU *c)
{
    uint64_t p = A(0);
    RET(p && (rd64(p) != 0 || rd64(p + 8) != 0) ? 1 : 0);
}
static void msvcp_exc_swap_(CPU *c)
{
    if (A(0) && A(1)) {
        uint8_t tmp[16];
        memcpy(tmp, AP(0), 16);
        memcpy(AP(0), AP(1), 16);
        memcpy(AP(1), tmp, 16);
    }
    RETV();
}

static const w64_export_t dos2_compat_exports[] = {
    /* MSVCP140 timing & exception_ptr */
    { "MSVCP140.dll", "_Query_perf_frequency", msvcp_Query_perf_frequency_ },
    { "MSVCP140.dll", "_Query_perf_counter", msvcp_Query_perf_counter_ },
    { "MSVCP140.dll", "_Xtime_get_ticks", msvcp_Xtime_get_ticks_ },
    { "MSVCP140.dll", "?_Random_device@std@@YAIXZ", msvcp_Random_device_ },
    { "MSVCP140.dll", "?__ExceptionPtrCreate@@YAXPEAX@Z", msvcp_exc_create_ },
    { "MSVCP140.dll", "?__ExceptionPtrDestroy@@YAXPEAX@Z", msvcp_exc_create_ },
    { "MSVCP140.dll", "?__ExceptionPtrCopy@@YAXPEAXPEBX@Z", msvcp_exc_copy_ },
    { "MSVCP140.dll", "?__ExceptionPtrAssign@@YAXPEAXPEBX@Z", msvcp_exc_copy_ },
    { "MSVCP140.dll", "?__ExceptionPtrCurrentException@@YAXPEAX@Z", msvcp_exc_create_ },
    { "MSVCP140.dll", "?__ExceptionPtrToBool@@YA_NPEBX@Z", msvcp_exc_to_bool_ },
    { "MSVCP140.dll", "?__ExceptionPtrSwap@@YAXPEAX0@Z", msvcp_exc_swap_ },

    /* WS2_32 missing ordinals */
    { "WS2_32.dll", "#12", ws2_inet_ntoa_ },
    { "WS2_32.dll", "inet_ntoa", ws2_inet_ntoa_ },
    { "WS2_32.dll", "#52", ws2_gethostbyname_ },
    { "WS2_32.dll", "gethostbyname", ws2_gethostbyname_ },

    /* VCRUNTIME140 */
    { "VCRUNTIME140.dll", "__vcrt_InitializeCriticalSectionEx", vcrt_InitializeCriticalSectionEx_ },
    { "VCRUNTIME140.dll", "__std_type_info_destroy_list", vcrt_std_type_info_destroy_list_ },

    /* KERNEL32 */
    { "KERNEL32.dll", "SetHandleCount", k32_SetHandleCount_ },
    { "KERNEL32.dll", "GetWindowsDirectoryA", k32_GetWindowsDirectoryA_ },
    { "KERNEL32.dll", "GetWindowsDirectoryW", k32_GetWindowsDirectoryW_ },
    { "KERNEL32.dll", "SetThreadIdealProcessorEx", k32_SetThreadIdealProcessorEx_ },
    { "KERNEL32.dll", "K32GetModuleBaseNameA", k32_K32GetModuleBaseNameA_ },
    { "KERNEL32.dll", "Process32First", k32_Process32First_ },
    { "KERNEL32.dll", "Process32Next", k32_Process32First_ },
    { "KERNEL32.dll", "Process32FirstW", k32_Process32First_ },
    { "KERNEL32.dll", "Process32NextW", k32_Process32First_ },

    /* CRT locale & misc */
    { "api-ms-win-crt-locale-l1-1-0.dll", "_wsetlocale", crt_wsetlocale_ },
    { "api-ms-win-crt-locale-l1-1-0.dll", "_setmbcp", crt_setmbcp_ },
    { "api-ms-win-crt-locale-l1-1-0.dll", "_get_current_locale", crt_get_current_locale_ },
    { "api-ms-win-crt-convert-l1-1-0.dll", "mbstowcs", crt_mbstowcs_ },
    { "api-ms-win-crt-convert-l1-1-0.dll", "_itoa", crt_itoa_ },
    { "api-ms-win-crt-convert-l1-1-0.dll", "_strtoui64", crt_strtoui64_ },
    { "api-ms-win-crt-convert-l1-1-0.dll", "strtoull", crt_strtoui64_ },
    { "api-ms-win-crt-convert-l1-1-0.dll", "_strtoi64", crt_strtoi64_ },
    { "api-ms-win-crt-convert-l1-1-0.dll", "strtof", crt_strtof_ },
    { "api-ms-win-crt-utility-l1-1-0.dll", "bsearch_s", crt_bsearch_s_ },
    { "api-ms-win-crt-time-l1-1-0.dll", "_strtime", crt_strtime_ },
    { "api-ms-win-crt-time-l1-1-0.dll", "_strdate", crt_strdate_ },
    { "api-ms-win-crt-string-l1-1-0.dll", "strtok", crt_strtok_ },
    { "api-ms-win-crt-math-l1-1-0.dll", "_fdtest", crt_fdtest_ },
    { "api-ms-win-crt-math-l1-1-0.dll", "_dtest", crt_dtest_ },

    /* GDI32 / SHELL32 / USER32 / ADVAPI32 / COMCTL32 */
    { "GDI32.dll", "CreateDCW", gdi_CreateDCW_ },
    { "GDI32.dll", "CreateDCA", gdi_CreateDCW_ },
    { "GDI32.dll", "CreateDIBSection", gdi_CreateDIBSection_ },
    { "GDI32.dll", "CreateBitmap", gdi_CreateBitmap_ },
    { "GDI32.dll", "CreateCompatibleBitmap", gdi_CreateBitmap_ },
    { "GDI32.dll", "CreateCompatibleDC", gdi_CreateCompatibleDC_ },
    { "GDI32.dll", "DeleteDC", gdi_DeleteDC_ },
    { "GDI32.dll", "DeleteObject", gdi_DeleteObject_ },
    { "GDI32.dll", "SelectObject", gdi_SelectObject_ },
    { "SHELL32.dll", "ExtractIconExW", shell_ExtractIconExW_ },
    { "USER32.dll", "GetMenu", user_GetMenu_ },
    { "USER32.dll", "CreateIconIndirect", user_CreateIconIndirect_ },
    { "USER32.dll", "GetIconInfo", user_GetIconInfo_ },
    { "KERNEL32.dll", "FreeResource", k32_FreeResource_ },
    { "ADVAPI32.dll", "RegEnumKeyExA", advapi_no_more_items_ },
    { "ADVAPI32.dll", "RegEnumKeyExW", advapi_no_more_items_ },
    { "ADVAPI32.dll", "RegEnumValueA", advapi_no_more_items_ },
    { "ADVAPI32.dll", "RegEnumValueW", advapi_no_more_items_ },
    { "COMCTL32.dll", "#410", comctl_SetWindowSubclass_ },
    { "COMCTL32.dll", "#412", comctl_SetWindowSubclass_ },
    { "COMCTL32.dll", "#413", comctl_DefSubclassProc_ },
    { "COMCTL32.dll", "SetWindowSubclass", comctl_SetWindowSubclass_ },
    { "COMCTL32.dll", "RemoveWindowSubclass", comctl_SetWindowSubclass_ },
    { "COMCTL32.dll", "DefSubclassProc", comctl_DefSubclassProc_ },

    /* VCOMP140 (OpenMP) */
    { "VCOMP140.dll", "_vcomp_fork", vcomp_fork_ },
    { "VCOMP140.dll", "_vcomp_for_static_simple_init", vcomp_for_static_simple_init_ },
    { "VCOMP140.dll", "_vcomp_for_static_end", vcomp_for_static_end_ },
    { "VCOMP140.dll", "omp_get_num_threads", vcomp_get_num_threads_ },
    { "VCOMP140.dll", "omp_get_max_threads", vcomp_get_num_threads_ },
    { "VCOMP140.dll", "omp_get_thread_num", vcomp_get_thread_num_ },
    { "VCOMP140.dll", "_vcomp_barrier", vcomp_noop_ },
    { "VCOMP140.dll", "_vcomp_flush", vcomp_noop_ },

    /* MSVCRT (d3dcompiler_47) */
    { "msvcrt.dll", "??2@YAPEAX_K@Z", msvcrt_op_new_ },
    { "msvcrt.dll", "??3@YAXPEAX@Z", msvcrt_op_del_ },
    { "msvcrt.dll", "??_U@YAPEAX_K@Z", msvcrt_op_new_ },
    { "msvcrt.dll", "??_V@YAXPEAX@Z", msvcrt_op_del_ },
    { "msvcrt.dll", "_lock", vcomp_noop_ },
    { "msvcrt.dll", "_unlock", vcomp_noop_ },
    { "msvcrt.dll", "__dllonexit", msvcrt_dllonexit_ },
    { "msvcrt.dll", "_vsnprintf", msvcrt_vsnprintf_ },
    { "msvcrt.dll", "vsnprintf", msvcrt_vsnprintf_ },
    { "msvcrt.dll", "_snprintf", msvcrt_snprintf_ },
    { "msvcrt.dll", "snprintf", msvcrt_snprintf_ },
    { "msvcrt.dll", "_controlfp", msvcrt_controlfp_ },
    { "msvcrt.dll", "_controlfp_s", msvcrt_controlfp_s_ },
    { "msvcrt.dll", "_clearfp", msvcrt_clearfp_ },

    { 0 }
};

__attribute__((constructor(105))) static void dos2_compat_init(void)
{
    w64_register(dos2_compat_exports);
}
