/* mergesort.h - Stable merge sort (DSA #9): divide, sort halves, merge. O(n log n), O(n) extra space. */
#ifndef MERGESORT_H
#define MERGESORT_H
#include <stddef.h>

typedef int (*MergeCmp)(const void *a, const void *b);
/* Sorts n elements of size `size` in place. Returns 0 ok, -1 out of memory. */
int merge_sort(void *base, size_t n, size_t size, MergeCmp cmp);

typedef struct { int id; double value; } RankItem;   /* e.g. incident id + response time */
int rank_cmp_asc(const void *a, const void *b);
int merge_sort_rank(RankItem *items, size_t n);       /* ascending by value, ties by id */

#endif
