/* hashmap.c - separate chaining. bucket = hash(key) % nbuckets; collisions form a linked chain. */
#include "hashmap.h"
#include <stdlib.h>

static unsigned long long hash_key(long long k) {
    unsigned long long x = (unsigned long long)k;
    x *= 11400714819323198485ull;      /* Fibonacci hashing: spreads sequential ids */
    return x ^ (x >> 32);
}
static int bucket_of(const HashMap *m, long long k) { return (int)(hash_key(k) % (unsigned long long)m->nbuckets); }

HashMap *hashmap_create(int nbuckets) {
    HashMap *m = calloc(1, sizeof *m);
    if (!m) return NULL;
    if (nbuckets < 8) nbuckets = 8;
    m->bucket = calloc((size_t)nbuckets, sizeof(HNode *));
    if (!m->bucket) { free(m); return NULL; }
    m->nbuckets = nbuckets;
    return m;
}

void hashmap_destroy(HashMap *m) {
    if (!m) return;
    for (int i = 0; i < m->nbuckets; i++) {
        HNode *n = m->bucket[i];
        while (n) { HNode *nx = n->next; free(n); n = nx; }
    }
    free(m->bucket); free(m);
}

static int rehash(HashMap *m) {
    int nb = m->nbuckets * 2;
    HNode **nbk = calloc((size_t)nb, sizeof(HNode *));
    if (!nbk) return -1;
    for (int i = 0; i < m->nbuckets; i++) {
        HNode *n = m->bucket[i];
        while (n) {
            HNode *nx = n->next;
            int b = (int)(hash_key(n->key) % (unsigned long long)nb);
            n->next = nbk[b]; nbk[b] = n;
            n = nx;
        }
    }
    free(m->bucket); m->bucket = nbk; m->nbuckets = nb;
    return 0;
}

int hashmap_put(HashMap *m, long long key, void *value) {
    int b = bucket_of(m, key);
    for (HNode *n = m->bucket[b]; n; n = n->next)
        if (n->key == key) { n->value = value; return 0; }          /* update */
    if (m->count >= 2 * m->nbuckets) { if (rehash(m) != 0) return -1; b = bucket_of(m, key); }
    HNode *n = malloc(sizeof *n);
    if (!n) return -1;
    n->key = key; n->value = value; n->next = m->bucket[b]; m->bucket[b] = n;
    m->count++;
    return 0;
}

int hashmap_get(const HashMap *m, long long key, void **value) {
    for (HNode *n = m->bucket[bucket_of(m, key)]; n; n = n->next)
        if (n->key == key) { if (value) *value = n->value; return 1; }
    return 0;
}

int hashmap_remove(HashMap *m, long long key) {
    HNode **pp = &m->bucket[bucket_of(m, key)];
    while (*pp) {
        if ((*pp)->key == key) { HNode *d = *pp; *pp = d->next; free(d); m->count--; return 1; }
        pp = &(*pp)->next;
    }
    return 0;
}

int hashmap_bucket_len(const HashMap *m, int b) {
    int c = 0;
    if (b < 0 || b >= m->nbuckets) return 0;
    for (HNode *n = m->bucket[b]; n; n = n->next) c++;
    return c;
}
int hashmap_collisions(const HashMap *m) {
    int c = 0;
    for (int i = 0; i < m->nbuckets; i++) { int l = hashmap_bucket_len(m, i); if (l > 1) c += l - 1; }
    return c;
}
const HNode *hashmap_bucket_head(const HashMap *m, int b) { return (b >= 0 && b < m->nbuckets) ? m->bucket[b] : NULL; }
