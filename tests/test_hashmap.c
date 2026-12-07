#include <assert.h>
#include <stdio.h>
#include "hashmap.h"

int main(void) {
    HashMap *m = hashmap_create(8);
    int vals[1000];
    void *p;
    assert(!hashmap_get(m, 5, &p) && !hashmap_remove(m, 5));
    for (int i = 0; i < 1000; i++) { vals[i] = i * 7; assert(hashmap_put(m, i, &vals[i]) == 0); }
    assert(m->count == 1000 && m->nbuckets > 8);                      /* table grew */
    for (int i = 0; i < 1000; i++) { assert(hashmap_get(m, i, &p) == 1 && *(int *)p == i * 7); }
    assert(!hashmap_get(m, 5000, &p));
    int other = 42;
    assert(hashmap_put(m, 10, &other) == 0 && m->count == 1000);       /* update, no duplicate */
    assert(hashmap_get(m, 10, &p) && p == &other);
    assert(hashmap_remove(m, 10) == 1 && !hashmap_get(m, 10, &p) && m->count == 999);

    /* forced collisions: 4 buckets only, no growth until count >= 8 */
    HashMap *c = hashmap_create(8);
    c->nbuckets = 8;
    for (int i = 0; i < 12; i++) hashmap_put(c, i, &vals[i]);
    int total = 0;
    for (int b = 0; b < c->nbuckets; b++) total += hashmap_bucket_len(c, b);
    assert(total == 12 && hashmap_collisions(c) >= 1);                 /* 12 keys in <=16 buckets still share */
    for (int i = 0; i < 12; i++) assert(hashmap_get(c, i, &p) && p == &vals[i]);   /* chains still resolve */
    assert(hashmap_remove(c, 3) && !hashmap_get(c, 3, &p) && hashmap_get(c, 4, &p));
    hashmap_destroy(c);

    /* negative / large keys */
    assert(hashmap_put(m, -17, &other) == 0 && hashmap_get(m, -17, &p));
    assert(hashmap_put(m, 9876543210123LL, &other) == 0 && hashmap_get(m, 9876543210123LL, &p));
    hashmap_destroy(m);
    puts("test_hashmap OK");
    return 0;
}
