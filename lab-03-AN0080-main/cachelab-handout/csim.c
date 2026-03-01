/* 
 * csim.c - Cache simulator
 * Name: Chenglin Liu
 * Illinois Tech Username: cliu143
 * Number: A20563463
 */

#include "cachelab.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>

typedef struct {
    int valid;
    unsigned long long tag;
    unsigned long long lru;
} line_t;

typedef struct {
    line_t *lines;
} set_t;

typedef struct {
    int s;
    int E;
    int b;
    int S;
    set_t *sets;
} cache_t;

int verbose = 0;
unsigned long long current_time = 0;

void init_cache(cache_t *cache, int s, int E, int b) {
    cache->s = s;
    cache->E = E;
    cache->b = b;
    cache->S = 1 << s;

    cache->sets = (set_t *)malloc(cache->S * sizeof(set_t));
    if (cache->sets == NULL) {
        fprintf(stderr, "malloc sets failed\n");
        exit(1);
    }

    for (int i = 0; i < cache->S; i++) {
        cache->sets[i].lines = (line_t *)malloc(E * sizeof(line_t));
        if (cache->sets[i].lines == NULL) {
            fprintf(stderr, "malloc lines failed\n");
            exit(1);
        }
        for (int j = 0; j < E; j++) {
            cache->sets[i].lines[j].valid = 0;
            cache->sets[i].lines[j].tag = 0;
            cache->sets[i].lines[j].lru = 0;
        }
    }
}

void free_cache(cache_t *cache) {
    if (cache->sets == NULL) return;
    for (int i = 0; i < cache->S; i++) {
        free(cache->sets[i].lines);
    }
    free(cache->sets);
}

int access_cache(cache_t *cache,
                 unsigned long long addr,
                 int *hit_count,
                 int *miss_count,
                 int *eviction_count) {
    current_time++;

    int s = cache->s;
    int E = cache->E;
    int b = cache->b;

    unsigned long long set_index = (addr >> b) & ((1ULL << s) - 1);
    unsigned long long tag = addr >> (s + b);

    set_t *set = &cache->sets[set_index];
    line_t *lines = set->lines;

    for (int i = 0; i < E; i++) {
        if (lines[i].valid && lines[i].tag == tag) {
            (*hit_count)++;
            lines[i].lru = current_time;
            return 0;
        }
    }

    (*miss_count)++;

    int empty_index = -1;
    for (int i = 0; i < E; i++) {
        if (!lines[i].valid) {
            empty_index = i;
            break;
        }
    }

    if (empty_index != -1) {
        lines[empty_index].valid = 1;
        lines[empty_index].tag = tag;
        lines[empty_index].lru = current_time;
        return 1;
    }

    int victim = 0;
    unsigned long long min_lru = lines[0].lru;
    for (int i = 1; i < E; i++) {
        if (lines[i].lru < min_lru) {
            min_lru = lines[i].lru;
            victim = i;
        }
    }

    (*eviction_count)++;

    lines[victim].tag = tag;
    lines[victim].lru = current_time;

    return 2;
}

void print_usage(char *argv0) {
    printf("Usage: %s [-hv] -s <s> -E <E> -b <b> -t <tracefile>\n", argv0);
    printf("Options:\n");
    printf("  -h         Print this help message.\n");
    printf("  -v         Optional verbose flag.\n");
    printf("  -s <s>     Number of set index bits.\n");
    printf("  -E <E>     Number of lines per set.\n");
    printf("  -b <b>     Number of block offset bits.\n");
    printf("  -t <file>  Trace file.\n");
}

int main(int argc, char **argv) {
    int s = -1;
    int E = -1;
    int b = -1;
    char *tracefile = NULL;

    int opt;
    while ((opt = getopt(argc, argv, "hvs:E:b:t:")) != -1) {
        switch (opt) {
        case 'h':
            print_usage(argv[0]);
            return 0;
        case 'v':
            verbose = 1;
            break;
        case 's':
            s = atoi(optarg);
            break;
        case 'E':
            E = atoi(optarg);
            break;
        case 'b':
            b = atoi(optarg);
            break;
        case 't':
            tracefile = optarg;
            break;
        default:
            print_usage(argv[0]);
            return 1;
        }
    }

    if (s < 0 || E <= 0 || b < 0 || tracefile == NULL) {
        print_usage(argv[0]);
        return 1;
    }

    cache_t cache;
    init_cache(&cache, s, E, b);

    int hit_count = 0;
    int miss_count = 0;
    int eviction_count = 0;

    FILE *fp = fopen(tracefile, "r");
    if (fp == NULL) {
        fprintf(stderr, "Could not open trace file %s\n", tracefile);
        free_cache(&cache);
        return 1;
    }

    char op;
    unsigned long long addr;
    int size;

    while (fscanf(fp, " %c %llx,%d", &op, &addr, &size) == 3) {
        if (op == 'I') {
            continue;
        }

        if (verbose) {
            printf("%c %llx,%d ", op, addr, size);
        }

        if (op == 'L' || op == 'S') {
            int result = access_cache(&cache, addr,
                                      &hit_count, &miss_count, &eviction_count);
            if (verbose) {
                if (result == 0)
                    printf("hit\n");
                else if (result == 1)
                    printf("miss\n");
                else
                    printf("miss eviction\n");
            }
        } else if (op == 'M') {
            int r1 = access_cache(&cache, addr,
                                  &hit_count, &miss_count, &eviction_count);
            access_cache(&cache, addr,
                         &hit_count, &miss_count, &eviction_count);

            if (verbose) {
                if (r1 == 0)
                    printf("hit ");
                else if (r1 == 1)
                    printf("miss ");
                else
                    printf("miss eviction ");
                printf("hit\n");
            }
        }
    }

    fclose(fp);

    printSummary(hit_count, miss_count, eviction_count);
    free_cache(&cache);
    return 0;
}
