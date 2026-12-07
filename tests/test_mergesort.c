#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "mergesort.h"

static int icmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
typedef struct { int key, order; } P;
static int pcmp(const void *a, const void *b) { return ((const P *)a)->key - ((const P *)b)->key; }

int main(void) {
    assert(merge_sort(NULL, 0, sizeof(int), icmp) == 0);
    int one[1] = {5}; assert(merge_sort(one, 1, sizeof(int), icmp) == 0 && one[0] == 5);
    int a[8] = {5, 2, 9, 1, 5, 6, -3, 0};
    assert(merge_sort(a, 8, sizeof(int), icmp) == 0);
    int e[8] = {-3, 0, 1, 2, 5, 5, 6, 9};
    for (int i = 0; i < 8; i++) assert(a[i] == e[i]);

    srand(11);
    int big[2001];
    for (int i = 0; i < 2001; i++) big[i] = rand() % 500;
    merge_sort(big, 2001, sizeof(int), icmp);
    for (int i = 1; i < 2001; i++) assert(big[i - 1] <= big[i]);

    P p[300];                                         /* stability: equal keys keep original order */
    for (int i = 0; i < 300; i++) { p[i].key = rand() % 5; p[i].order = i; }
    merge_sort(p, 300, sizeof(P), pcmp);
    for (int i = 1; i < 300; i++) assert(p[i - 1].key < p[i].key || (p[i - 1].key == p[i].key && p[i - 1].order < p[i].order));

    RankItem r[4] = {{7, 12.5}, {3, 4.0}, {9, 4.0}, {1, 30.0}};   /* tie on 4.0 -> id order */
    assert(merge_sort_rank(r, 4) == 0);
    assert(r[0].id == 3 && r[1].id == 9 && r[2].id == 7 && r[3].id == 1);
    puts("test_mergesort OK");
    return 0;
}
