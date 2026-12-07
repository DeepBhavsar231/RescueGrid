/* mergesort.c - top-down merge sort. Merging takes from the LEFT half on ties => stable. */
#include "mergesort.h"
#include <stdlib.h>
#include <string.h>

static void msort(unsigned char *a, unsigned char *tmp, size_t lo, size_t hi, size_t sz, MergeCmp cmp) {
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    msort(a, tmp, lo, mid, sz, cmp);
    msort(a, tmp, mid, hi, sz, cmp);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (cmp(a + i * sz, a + j * sz) <= 0) { memcpy(tmp + k * sz, a + i * sz, sz); i++; }
        else                                  { memcpy(tmp + k * sz, a + j * sz, sz); j++; }
        k++;
    }
    while (i < mid) { memcpy(tmp + k * sz, a + i * sz, sz); i++; k++; }
    while (j < hi)  { memcpy(tmp + k * sz, a + j * sz, sz); j++; k++; }
    memcpy(a + lo * sz, tmp + lo * sz, (hi - lo) * sz);
}

int merge_sort(void *base, size_t n, size_t size, MergeCmp cmp) {
    if (n < 2) return 0;
    unsigned char *tmp = malloc(n * size);
    if (!tmp) return -1;
    msort(base, tmp, 0, n, size, cmp);
    free(tmp);
    return 0;
}

int rank_cmp_asc(const void *a, const void *b) {
    const RankItem *x = a, *y = b;
    if (x->value < y->value) return -1;
    if (x->value > y->value) return 1;
    return (x->id > y->id) - (x->id < y->id);
}
int merge_sort_rank(RankItem *items, size_t n) { return merge_sort(items, n, sizeof(RankItem), rank_cmp_asc); }
