#include "wpbt_core.h"

#define LINE_CAP 256u

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} line;

const char *wpbt_status_name(wpbt_status s) {
    switch (s) {
        case WPBT_OK: return "OK";
        case WPBT_NOT_AVAILABLE: return "NOT_AVAILABLE";
        case WPBT_INVALID_INPUT: return "INVALID_INPUT";
        case WPBT_NO_MEMORY: return "NO_MEMORY";
        case WPBT_LIMIT_EXCEEDED: return "LIMIT_EXCEEDED";
        case WPBT_OUTPUT_ERROR: return "OUTPUT_ERROR";
        default: return "UNKNOWN";
    }
}

/* 固定容量輸出，拒絕越界，不依賴格式化函式。 */
static int put(line *l, char c) {
    if (l->len >= l->cap) return 0;
    l->data[l->len++] = c;
    return 1;
}
static int puts_bounded(line *l, const char *s) {
    while (*s != '\0') if (!put(l, *s++)) return 0;
    return 1;
}
static int put_number(line *l, uint64_t v) {
    char digits[20];
    size_t n = 0;
    do { digits[n++] = (char)('0' + v % 10u); v /= 10u; } while (v != 0);
    while (n) if (!put(l, digits[--n])) return 0;
    return 1;
}
static wpbt_status emit(line *l, const wpbt_services *s) {
    if (!put(l, '\n')) return WPBT_LIMIT_EXCEEDED;
    if (s->write(s->opaque, l->data, l->len) != 0) return WPBT_OUTPUT_ERROR;
    l->len = 0;
    return WPBT_OK;
}
static wpbt_status emit_number(line *l, const wpbt_services *s,
                               const char *name, wpbt_number v) {
    if (!puts_bounded(l, name) || !put(l, '=')) return WPBT_LIMIT_EXCEEDED;
    if (v.status == WPBT_OK) {
        if (!put_number(l, v.value)) return WPBT_LIMIT_EXCEEDED;
    } else if (!puts_bounded(l, wpbt_status_name(v.status))) return WPBT_LIMIT_EXCEEDED;
    return emit(l, s);
}
static wpbt_status emit_text(line *l, const wpbt_services *s, const char *name, const wpbt_text *os) {
    if (!puts_bounded(l, name) || !put(l, '=')) return WPBT_LIMIT_EXCEEDED;
    if (os->status == WPBT_OK) {
        size_t i;
        for (i = 0; i < sizeof os->value; ++i) {
            unsigned char c = (unsigned char)os->value[i];
            if (!c) break;
            /* 不讓控制字元破壞單行診斷格式。 */
            if (!put(l, (c >= 32 && c <= 126) ? (char)c : '?')) return WPBT_LIMIT_EXCEEDED;
        }
        if (i == sizeof os->value) return WPBT_INVALID_INPUT;
    } else if (!puts_bounded(l, wpbt_status_name(os->status))) return WPBT_LIMIT_EXCEEDED;
    return emit(l, s);
}

wpbt_status wpbt_run(const wpbt_context *c, const wpbt_services *s) {
    line out;
    wpbt_status result;
    if (!c || !s || !s->allocate || !s->release || !s->write) return WPBT_INVALID_INPUT;
    out.data = s->allocate(s->opaque, LINE_CAP);
    if (!out.data) return WPBT_NO_MEMORY;
    out.cap = LINE_CAP;
    out.len = 0;
    /* 任一步失敗立即離開，統一釋放自有緩衝區。 */
    if (!puts_bounded(&out, "mode=host-diagnostic")) result = WPBT_LIMIT_EXCEEDED;
    else result = emit(&out, s);
    if (result == WPBT_OK) result = emit_number(&out, s, "pid", c->pid);
    if (result == WPBT_OK) result = emit_number(&out, s, "session_id", c->session_id);
    if (result == WPBT_OK) result = emit_number(&out, s, "argument_count", c->argc);
    if (result == WPBT_OK) result = emit_text(&out, s, "os", &c->os);
    if (result == WPBT_OK) result = emit_text(&out, s, "architecture", &c->architecture);
    if (result == WPBT_OK) result = emit_number(&out, s, "logical_processors", c->logical_processors);
    if (result == WPBT_OK) result = emit_number(&out, s, "page_size", c->page_size);
    if (result == WPBT_OK) result = emit_number(&out, s, "physical_memory_bytes", c->physical_memory_bytes);
    if (result == WPBT_OK) result = emit_number(&out, s, "available_memory_bytes", c->available_memory_bytes);
    if (result == WPBT_OK) {
        if (!puts_bounded(&out, "status=OK")) result = WPBT_LIMIT_EXCEEDED;
        else result = emit(&out, s);
    }
    s->release(s->opaque, out.data);
    return result;
}
