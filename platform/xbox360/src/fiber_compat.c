/* fiber_compat.c (xsdk) - fibras cooperativas na pilha do proprio port, sem minicoro: a troca de contexto e
 * fiber_swap (fiber_xsdk.S). A API e a de runner/fiber_compat.h, incluindo o snapshot da pilha (guardar/voltar). */
#include "fiber_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <sys/mman.h>

typedef struct __attribute__((aligned(16))) FiberCtx {
    uint64_t sp, lr, cr, r2;
    uint64_t gpr[18];
    double fpr[18];
    unsigned char vr[12 * 16] __attribute__((aligned(16)));
} FiberCtx;

extern void fiber_swap(FiberCtx *from, FiberCtx *to);
extern void fiber_start(void);

#define FIBER_IMPL_MAGIC 0x46494252u
#define FIBER_SNAP_MAGIC 0x46534E50u
#define FIBER_SNAP_VERSION 2u
#define FIBER_SNAP_RED_ZONE 256u

typedef struct fiber_impl {
    uint32_t magic;
    int is_thread;
    int started;
    fiber_entry_fn entry;
    void *arg;
    unsigned char *map;
    size_t map_size;
    size_t guard_size;
    uintptr_t stack_lo;
    uintptr_t stack_top;
    FiberCtx ctx;
} fiber_impl;

typedef struct FiberSnapHeader {
    uint32_t magic;
    uint32_t version;
    uint64_t stack_lo;
    uint64_t stack_top;
    uint64_t span_lo;
    uint64_t span_len;
    uint32_t ctx_size;
    uint32_t reserved;
} FiberSnapHeader;

extern int NtAllocateVirtualMemory(void **base, uint32_t *size_bytes, uint32_t allocation_type, uint32_t protect, uint32_t debug_memory);
/* a pilha do jogo num endereco fixo: os ponteiros guardados num jogo salvo valem na proxima vez que o port abrir
   (o .xex ja carrega sempre no mesmo lugar). Se o endereco estiver ocupado, usa mmap: o carregamento de um save
   antigo e' recusado pela conferencia de stack_lo, sem risco. */
#define FIBER_FIXED_BASE 0x50000000u
int g_fiber_fixed;
extern void xlog(const char *fmt, ...);
extern volatile uint32_t g_b360_where;
static fiber_impl *s_thread = NULL;
static fiber_impl *s_current = NULL;
static fiber_impl *s_created = NULL;
static volatile unsigned s_n_created, s_n_switch, s_n_back;

static FIBER_NORETURN void fiber_fatal(const char *what)
{
    xlog("[fiber] FATAL: %s", what);
    fprintf(stderr, "[fiber] FATAL: %s\n", what);
    fflush(stderr);
    abort();
}

static size_t align_up(size_t v, size_t a) { return (v + (a - 1)) & ~(a - 1); }

/* entrada em C (chamada por fiber_start com r14 = a propria fibra) */
static void fiber_c_entry(void *p)
{
    fiber_impl *f = (fiber_impl *)p;
    f->entry(f->arg);
    fiber_fatal("fiber entry returned (it is contracted to loop forever)");
}

static void fiber_prepare(fiber_impl *f)
{
    memset(&f->ctx, 0, sizeof f->ctx);
    uintptr_t sp = (f->stack_top - 64u) & ~(uintptr_t)15u;
    *(uint32_t *)sp = 0; /* back chain */
    f->ctx.sp = sp;
    f->ctx.lr = (uint64_t)(uintptr_t)&fiber_start;
    f->ctx.gpr[0] = (uint64_t)(uintptr_t)f;                 /* r14 */
    f->ctx.gpr[1] = (uint64_t)(uintptr_t)&fiber_c_entry;    /* r15 */
    {
        uint64_t r2v;
        __asm__ volatile("mr %0, 2" : "=r"(r2v));
        f->ctx.r2 = r2v;
    }
    f->started = 0;
}

static fiber_impl *as_created(fiber_t fiber, const char *op)
{
    fiber_impl *f = (fiber_impl *)fiber;
    if (!f || f->magic != FIBER_IMPL_MAGIC || f->is_thread)
        return NULL;
    if (f == s_current) {
        char msg[128];
        snprintf(msg, sizeof msg, "%s on the currently running fiber", op);
        fiber_fatal(msg);
    }
    return f;
}

fiber_t fiber_convert_thread(void)
{
    if (s_thread)
        return (fiber_t)s_thread;
    fiber_impl *f = (fiber_impl *)memalign(16, sizeof *f);
    if (!f) return NULL;
    memset(f, 0, sizeof *f);
    f->magic = FIBER_IMPL_MAGIC;
    f->is_thread = 1;
    s_thread = f;
    s_current = f;
    return (fiber_t)f;
}

fiber_t fiber_create(size_t commit, size_t reserve, fiber_entry_fn entry, void *arg)
{
    if (!entry) return NULL;
    const size_t page = 4096;
    size_t stack_size = reserve > commit ? reserve : commit;
    if (stack_size < 65536) stack_size = 65536;
    stack_size = align_up(stack_size, page);
    const size_t guard = 16 * page;
    static fiber_impl first __attribute__((aligned(16)));   /* idem: a fibra do jogo tambem no mesmo endereco */
    static int first_used;
    fiber_impl *f = first_used ? (fiber_impl *)memalign(16, sizeof *f) : &first;
    if (!f) return NULL;
    memset(f, 0, sizeof *f);
    f->magic = FIBER_IMPL_MAGIC;
    f->entry = entry;
    f->arg = arg;
    f->guard_size = guard;
    f->map_size = guard + stack_size;
    void *m = NULL;
    if (!first_used) {
        void *at = (void *)(uintptr_t)FIBER_FIXED_BASE;
        uint32_t bytes = (uint32_t)f->map_size;
        const int st = NtAllocateVirtualMemory(&at, &bytes, 0x3000u /* RESERVE | COMMIT */, 4u /* PAGE_READWRITE */, 0);
        if (st >= 0 && at == (void *)(uintptr_t)FIBER_FIXED_BASE) { m = at; g_fiber_fixed = 1; }
        else xlog("fiber: endereco fixo indisponivel (0x%08X)", (unsigned)st);
    }
    first_used = 1;
    if (!m) {
        m = mmap(NULL, f->map_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (m == MAP_FAILED) return NULL;
        mprotect(m, guard, PROT_NONE);
    }
    f->map = (unsigned char *)m;
    f->stack_lo = (uintptr_t)(f->map + guard);
    f->stack_top = (uintptr_t)(f->map + f->map_size);
    fiber_prepare(f);
    s_created = f;
    s_n_created++;
    return (fiber_t)f;
}

void fiber_switch(fiber_t target)
{
    fiber_impl *to = (fiber_impl *)target;
    fiber_impl *from = s_current;
    if (!to || to == from)
        return;
    if (!from || to->magic != FIBER_IMPL_MAGIC)
        fiber_fatal("fiber_switch with an unconverted thread or invalid target");
    if (from->is_thread == to->is_thread)
        fiber_fatal("unsupported switch (only thread <-> created fiber)");
    s_current = to;
    to->started = 1;
    s_n_switch++;
    fiber_swap(&from->ctx, &to->ctx);
    s_n_back++;
    s_current = from;
}

fiber_t fiber_current(void) { return (fiber_t)s_current; }

void fiber_destroy(fiber_t fiber)
{
    fiber_impl *f = as_created(fiber, "fiber_destroy");
    if (!f) return;
    f->magic = 0;   /* a fibra do jogo vive ate o fim do programa */
}

void fiber_revert_thread(void)
{
    if (s_thread && s_current == s_thread) {
        s_thread->magic = 0;
        free(s_thread);
        s_thread = NULL;
        s_current = NULL;
    }
}

int fiber_reset(fiber_t fiber, fiber_entry_fn entry, void *arg)
{
    fiber_impl *f = as_created(fiber, "fiber_reset");
    if (!f || !entry) return -1;
    f->entry = entry;
    f->arg = arg;
    fiber_prepare(f);
    return 0;
}

static int snap_span(const fiber_impl *f, uintptr_t *span_lo)
{
    uintptr_t sp = (uintptr_t)(uint32_t)f->ctx.sp;
    if (sp < f->stack_lo || sp > f->stack_top) return -1;
    uintptr_t lo = sp - FIBER_SNAP_RED_ZONE;
    if (sp < f->stack_lo + FIBER_SNAP_RED_ZONE) lo = f->stack_lo;
    *span_lo = lo;
    return 0;
}

size_t fiber_snapshot_bound(fiber_t fiber)
{
    fiber_impl *f = as_created(fiber, "fiber_snapshot_bound");
    uintptr_t lo;
    if (!f || snap_span(f, &lo) != 0) return 0;
    return sizeof(FiberSnapHeader) + sizeof(FiberCtx) + (size_t)(f->stack_top - lo);
}

size_t fiber_snapshot_save(fiber_t fiber, void *dst, size_t cap)
{
    fiber_impl *f = as_created(fiber, "fiber_snapshot_save");
    uintptr_t lo;
    if (!f || !dst || snap_span(f, &lo) != 0) return 0;
    size_t span = (size_t)(f->stack_top - lo);
    size_t need = sizeof(FiberSnapHeader) + sizeof(FiberCtx) + span;
    if (cap < need) return 0;
    FiberSnapHeader h;
    memset(&h, 0, sizeof h);
    h.magic = FIBER_SNAP_MAGIC;
    h.version = FIBER_SNAP_VERSION;
    h.stack_lo = (uint64_t)f->stack_lo;
    h.stack_top = (uint64_t)f->stack_top;
    h.span_lo = (uint64_t)lo;
    h.span_len = (uint64_t)span;
    h.ctx_size = (uint32_t)sizeof(FiberCtx);
    unsigned char *out = (unsigned char *)dst;
    memcpy(out, &h, sizeof h);
    memcpy(out + sizeof h, &f->ctx, sizeof(FiberCtx));
    memcpy(out + sizeof h + sizeof(FiberCtx), (const void *)lo, span);
    return need;
}

int fiber_snapshot_load(fiber_t fiber, const void *src, size_t len)
{
    fiber_impl *f = as_created(fiber, "fiber_snapshot_load");
    if (!f || !src) return -1;
    if (len < sizeof(FiberSnapHeader) + sizeof(FiberCtx)) return -2;
    FiberSnapHeader h;
    memcpy(&h, src, sizeof h);
    if (h.magic != FIBER_SNAP_MAGIC || h.version != FIBER_SNAP_VERSION || h.ctx_size != sizeof(FiberCtx) ||
        len != sizeof h + sizeof(FiberCtx) + h.span_len)
        return -2;
    if (h.stack_lo != (uint64_t)f->stack_lo || h.stack_top != (uint64_t)f->stack_top)
        return -3;
    if (h.span_lo < h.stack_lo || h.span_lo > h.stack_top || h.span_lo + h.span_len != h.stack_top)
        return -4;
    const unsigned char *in = (const unsigned char *)src;
    FiberCtx *ctx = (FiberCtx *)memalign(16, sizeof(FiberCtx));
    memcpy(ctx, in + sizeof h, sizeof *ctx);
    uintptr_t sp = (uintptr_t)(uint32_t)ctx->sp;
    if (sp < (uintptr_t)h.span_lo || sp > (uintptr_t)h.stack_top) { free(ctx); return -4; }
    memcpy((void *)(uintptr_t)h.span_lo, in + sizeof h + sizeof *ctx, (size_t)h.span_len);
    memcpy(&f->ctx, ctx, sizeof *ctx);
    free(ctx);
    return 0;
}

int fiber_stack_range(fiber_t fiber, uintptr_t *lo, uintptr_t *top)
{
    fiber_impl *f = (fiber_impl *)fiber;
    if (!f || f->magic != FIBER_IMPL_MAGIC || f->is_thread) return -1;
    if (lo) *lo = f->stack_lo;
    if (top) *top = f->stack_top;
    return 0;
}

int b360_fiber_dump(char *buf, int n)
{
    int k = snprintf(buf, n, "cur=%s", s_current ? (s_current->is_thread ? "thread" : "jogo") : "?");
    if (s_thread) k += snprintf(buf + k, n - k, " T[sp=%llx lr=%llx]", (unsigned long long)s_thread->ctx.sp, (unsigned long long)s_thread->ctx.lr);
    if (s_created) k += snprintf(buf + k, n - k, " G[sp=%llx lr=%llx lo=%lx top=%lx]", (unsigned long long)s_created->ctx.sp,
                                (unsigned long long)s_created->ctx.lr, (unsigned long)s_created->stack_lo, (unsigned long)s_created->stack_top);
    k += snprintf(buf + k, n - k, " criadas=%u trocas=%u voltas=%u G=%p T=%p", s_n_created, s_n_switch, s_n_back, (void *)s_created, (void *)s_thread);
    return k;
}
