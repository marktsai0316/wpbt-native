#include "wpbt_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#include <sys/utsname.h>
#endif

/* 一般互動式測試程式，非 Native Subsystem，也不會在開機階段啟動。 */
static void *host_alloc(void *unused, size_t n) { (void)unused; return malloc(n); }
static void host_release(void *unused, void *ptr) { (void)unused; free(ptr); }
static int host_write(void *unused, const char *data, size_t n) {
    (void)unused;
    return fwrite(data, 1, n, stdout) == n ? 0 : -1;
}

/* 統一處理欄位不存在或過長，不截斷後冒充成功。 */
static void set_text(wpbt_text *t, const char *value) {
    int count = snprintf(t->value, sizeof t->value, "%s", value);
    t->status = count >= 0 && (size_t)count < sizeof t->value ? WPBT_OK : WPBT_NOT_AVAILABLE;
}
#ifndef _WIN32
static wpbt_number positive(long v) {
    return v > 0 ? (wpbt_number){WPBT_OK, (uint64_t)v} :
                   (wpbt_number){WPBT_NOT_AVAILABLE, 0};
}
static wpbt_number pages_to_bytes(long pages, long size) {
    if (pages < 0 || size <= 0 || (uint64_t)pages > UINT64_MAX / (uint64_t)size)
        return (wpbt_number){WPBT_NOT_AVAILABLE, 0};
    return (wpbt_number){WPBT_OK, (uint64_t)pages * (uint64_t)size};
}
#endif

int main(int argc, char **argv) {
    wpbt_context c = {0};
    wpbt_services s = {host_alloc, host_release, host_write, NULL};
    wpbt_status result;
    (void)argv; /* 不保留也不輸出參數內容，避免洩漏敏感字串。 */
    c.argc = (wpbt_number){WPBT_OK, (uint64_t)argc};
    c.os.status = WPBT_NOT_AVAILABLE;
    c.session_id.status = WPBT_NOT_AVAILABLE;
    c.architecture.status = WPBT_NOT_AVAILABLE;
    c.logical_processors.status = WPBT_NOT_AVAILABLE;
    c.page_size.status = WPBT_NOT_AVAILABLE;
    c.physical_memory_bytes.status = WPBT_NOT_AVAILABLE;
    c.available_memory_bytes.status = WPBT_NOT_AVAILABLE;
#ifdef _WIN32
    {
        DWORD sid;
        SYSTEM_INFO info = {0};
        MEMORYSTATUSEX memory = {0};
        GetNativeSystemInfo(&info);
        switch (info.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: set_text(&c.architecture, "x86-64"); break;
        case PROCESSOR_ARCHITECTURE_INTEL: set_text(&c.architecture, "x86"); break;
        case PROCESSOR_ARCHITECTURE_ARM64: set_text(&c.architecture, "ARM64"); break;
        default: break;
        }
        if (info.dwNumberOfProcessors)
            c.logical_processors = (wpbt_number){WPBT_OK, info.dwNumberOfProcessors};
        if (info.dwPageSize)
            c.page_size = (wpbt_number){WPBT_OK, info.dwPageSize};
        memory.dwLength = sizeof memory;
        if (GlobalMemoryStatusEx(&memory)) {
            c.physical_memory_bytes = (wpbt_number){WPBT_OK, memory.ullTotalPhys};
            c.available_memory_bytes = (wpbt_number){WPBT_OK, memory.ullAvailPhys};
        }
        c.pid = (wpbt_number){WPBT_OK, (uint64_t)GetCurrentProcessId()};
        if (ProcessIdToSessionId(GetCurrentProcessId(), &sid))
            c.session_id = (wpbt_number){WPBT_OK, (uint64_t)sid};
        /* 版本資訊暫列待驗證，避免版本相容性 API 得到誤導結果。 */
    }
#else
    {
        struct utsname u;
        long page_size = sysconf(_SC_PAGESIZE);
        c.logical_processors = positive(sysconf(_SC_NPROCESSORS_ONLN));
        c.page_size = positive(page_size);
        c.physical_memory_bytes = pages_to_bytes(sysconf(_SC_PHYS_PAGES), page_size);
        c.available_memory_bytes = pages_to_bytes(sysconf(_SC_AVPHYS_PAGES), page_size);
        c.pid = (wpbt_number){WPBT_OK, (uint64_t)getpid()};
        /* POSIX session 與 Windows Session 並非相同概念，故不混用。 */
        if (uname(&u) == 0) {
            set_text(&c.architecture, u.machine);
            int n = snprintf(c.os.value, sizeof c.os.value, "%s %s", u.sysname, u.release);
            if (n >= 0 && (size_t)n < sizeof c.os.value) c.os.status = WPBT_OK;
        }
    }
#endif
    result = wpbt_run(&c, &s);
    if (result != WPBT_OK) {
        fprintf(stderr, "diagnostic_error=%s\n", wpbt_status_name(result));
        return 1;
    }
    return fflush(stdout) == 0 ? 0 : 1;
}
