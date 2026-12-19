#ifndef WPBT_CORE_H
#define WPBT_CORE_H
#include <stddef.h>
#include <stdint.h>

typedef enum {
    WPBT_OK = 0, WPBT_NOT_AVAILABLE, WPBT_INVALID_INPUT, WPBT_NO_MEMORY,
    WPBT_LIMIT_EXCEEDED, WPBT_OUTPUT_ERROR
} wpbt_status;

typedef struct {
    wpbt_status status;
    uint64_t value;
} wpbt_number;

typedef struct {
    wpbt_status status;
    char value[128];
} wpbt_text;

typedef struct {
    wpbt_number pid, session_id, argc;
    wpbt_text os, architecture;
    wpbt_number logical_processors, page_size, physical_memory_bytes, available_memory_bytes;
} wpbt_context;

typedef struct {
    void *(*allocate)(void *opaque, size_t size);
    void (*release)(void *opaque, void *ptr);
    int (*write)(void *opaque, const char *data, size_t length);
    void *opaque;
} wpbt_services;

/* 核心只接受已整理的診斷資料，不讀取系統或其他程序。 */
wpbt_status wpbt_run(const wpbt_context *context, const wpbt_services *services);
const char *wpbt_status_name(wpbt_status status);

#endif
