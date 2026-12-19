#include "wpbt_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char output[1024];
    size_t used;
    unsigned allocs, frees, writes;
    int reject_alloc, fail_write;
} fixture;

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static void *allocate(void *opaque, size_t size) {
    fixture *f = opaque;
    void *p;
    if (f->reject_alloc) return NULL;
    p = malloc(size);
    if (p) f->allocs++;
    return p;
}
static void release(void *opaque, void *p) {
    fixture *f = opaque;
    f->frees++;
    free(p);
}
static int write_data(void *opaque, const char *d, size_t n) {
    fixture *f = opaque;
    f->writes++;
    if (f->fail_write && f->writes == 2) return -1;
    if (n > sizeof f->output - 1u - f->used) return -1;
    memcpy(f->output + f->used, d, n);
    f->used += n;
    f->output[f->used] = 0;
    return 0;
}
int main(void) {
    fixture f = {0};
    wpbt_services s = {allocate, release, write_data, &f};
    wpbt_context c = {0};
    c.pid = (wpbt_number){WPBT_OK, UINT64_MAX};
    c.session_id.status = WPBT_NOT_AVAILABLE;
    c.argc = (wpbt_number){WPBT_OK, 1};
    c.os.status = WPBT_OK;
    strcpy(c.os.value, "Synthetic\nOS");
    c.architecture.status = WPBT_OK;
    strcpy(c.architecture.value, "x86-64");
    c.logical_processors = (wpbt_number){WPBT_OK, 8};
    c.page_size = (wpbt_number){WPBT_OK, 4096};
    c.physical_memory_bytes = (wpbt_number){WPBT_OK, UINT64_C(17179869184)};
    c.available_memory_bytes.status = WPBT_NOT_AVAILABLE;
    CHECK(wpbt_run(&c, &s) == WPBT_OK);
    CHECK(f.allocs == 1 && f.frees == 1);
    CHECK(strstr(f.output, "pid=18446744073709551615\n"));
    CHECK(strstr(f.output, "session_id=NOT_AVAILABLE\n"));
    CHECK(strstr(f.output, "os=Synthetic?OS\n"));
    CHECK(strstr(f.output, "architecture=x86-64\n"));
    CHECK(strstr(f.output, "logical_processors=8\n"));
    CHECK(strstr(f.output, "page_size=4096\n"));
    CHECK(strstr(f.output, "physical_memory_bytes=17179869184\n"));
    CHECK(strstr(f.output, "available_memory_bytes=NOT_AVAILABLE\n"));
    CHECK(strstr(f.output, "status=OK\n"));
    puts("PASS: normal, uint64 boundary, unavailable, sanitization, cleanup");

    memset(&f, 0, sizeof f); f.reject_alloc = 1;
    CHECK(wpbt_run(&c, &s) == WPBT_NO_MEMORY);
    CHECK(f.allocs == 0 && f.frees == 0 && f.writes == 0);
    puts("PASS: allocation failure");

    memset(&f, 0, sizeof f); f.fail_write = 1;
    CHECK(wpbt_run(&c, &s) == WPBT_OUTPUT_ERROR);
    CHECK(f.allocs == 1 && f.frees == 1);
    puts("PASS: output failure and cleanup");

    memset(&f, 0, sizeof f); memset(c.os.value, 'X', sizeof c.os.value);
    CHECK(wpbt_run(&c, &s) == WPBT_INVALID_INPUT);
    CHECK(f.allocs == f.frees);
    CHECK(strstr(f.output, "status=OK") == NULL);
    puts("PASS: malformed string handling");

    CHECK(wpbt_run(NULL, &s) == WPBT_INVALID_INPUT);
    CHECK(wpbt_run(&c, NULL) == WPBT_INVALID_INPUT);
    s.write = NULL;
    CHECK(wpbt_run(&c, &s) == WPBT_INVALID_INPUT);
    puts("PASS: invalid inputs");
    return 0;
}
