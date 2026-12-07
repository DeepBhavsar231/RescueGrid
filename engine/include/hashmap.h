/* hashmap.h - Hash table with separate chaining (DSA #7): ID -> pointer lookup.
 * Collisions (two keys, same bucket) are chained in a linked list per bucket.
 * Table doubles when load factor exceeds 2.0. Average O(1) get/put. */
#ifndef HASHMAP_H
#define HASHMAP_H

typedef struct HNode { long long key; void *value; struct HNode *next; } HNode;
typedef struct { HNode **bucket; int nbuckets; int count; } HashMap;

HashMap *hashmap_create(int nbuckets);
void     hashmap_destroy(HashMap *m);          /* frees nodes, NOT the values */
int      hashmap_put(HashMap *m, long long key, void *value);  /* insert or update; 0 ok */
int      hashmap_get(const HashMap *m, long long key, void **value); /* 1 found, 0 not */
int      hashmap_remove(HashMap *m, long long key);            /* 1 removed, 0 not found */
int      hashmap_bucket_len(const HashMap *m, int b);
int      hashmap_collisions(const HashMap *m);  /* number of entries sharing a bucket with an earlier one */
const HNode *hashmap_bucket_head(const HashMap *m, int b);

#endif
