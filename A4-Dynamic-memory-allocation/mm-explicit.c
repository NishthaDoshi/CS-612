/*
 ******************************************************************************
 *                              mm-explicit.c                                 *
 *     64-bit struct-based allocator with an EXPLICIT free list (LIFO)        *
 *                                                                            *
 *  This file extends mm-reference.c (Lecture 15, implicit list).            *
 *  The block format, headers, footers and coalescing are unchanged.         *
 *  What is new:                                                              *
 *    - Each FREE block stores two pointers in its (unused) payload:          *
 *        next: the next free block in the list                               *
 *        prev: the previous free block in the list                           *
 *    - free_root points to the first free block.                             *
 *    - find_fit searches only the free blocks (first fit).                   *
 *    - Freed blocks are inserted at the root (LIFO policy).                  *
 *    - After splitting, the free remainder takes the place of the old        *
 *      block in the list (slide "Allocating From Explicit Free Lists").      *
 *                                                                            *
 *  Free block layout (8-byte words):                                         *
 *     | header | next | prev | ... unused ... | footer |                     *
 *  Minimum block size: 4 words = 32 bytes (header, next, prev, footer).      *
 *                                                                            *
 *  Compile with -DADDR_ORDER to insert freed blocks in address order          *
 *  instead (make mm-explicit-ao).                                            *
 ******************************************************************************
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include <inttypes.h>

#include "mm.h"

/* Basic constants */

typedef uint64_t word_t;

// Word and header size (bytes)
static const size_t wsize = sizeof(word_t);

// Double word size (bytes)
static const size_t dsize = 2 * sizeof(word_t);

/*
  Minimum block size (bytes): a free block must hold
  header + next + prev + footer = 4 words
*/
static const size_t min_block_size = 4 * sizeof(word_t);

// Mask to extract allocated bit from header
static const word_t alloc_mask = 0x1;

// All block sizes are multiples of 16, so the lower 4 bits are free for flags
static const word_t size_mask = ~(word_t) 0xF;

/* Representation of the header and payload of one block in the heap */
typedef struct block
{
    word_t header;
    unsigned char payload[0];
} block_t;

/* Global variables */

// Pointer to first block
static block_t *heap_start = NULL;
// Pointer to last block.  This is an empty, but allocated block
static block_t *heap_end = NULL;
// NEW: first block of the explicit free list (NULL if the list is empty)
static block_t *free_root = NULL;

/* Function prototypes for internal helper routines */

static block_t *find_fit(size_t asize);
static void coalesce_block(block_t *block);
static void split_block(block_t *block, size_t asize);

// NEW: free-list operations
static block_t *get_next_free(block_t *block);
static block_t *get_prev_free(block_t *block);
static void set_next_free(block_t *block, block_t *next);
static void set_prev_free(block_t *block, block_t *prev);
static void insert_free(block_t *block);
static void remove_free(block_t *block);
static void replace_free(block_t *old_block, block_t *new_block);

static size_t round_up(size_t size, size_t n);
static word_t pack(size_t size, bool alloc);

static size_t extract_size(word_t header);
static size_t get_size(block_t *block);

static bool extract_alloc(word_t header);
static bool get_alloc(block_t *block);

static void write_header(block_t *block, size_t size, bool alloc);
static void write_footer(block_t *block, size_t size, bool alloc);

static block_t *payload_to_header(void *bp);
static void *header_to_payload(block_t *block);
static word_t *header_to_footer(block_t *block);

static block_t *find_next(block_t *block);
static word_t *find_prev_footer(block_t *block);
static block_t *find_prev(block_t *block);


/*
  Initialize a heap to have byte_count bytes starting at address start.
  Assume start and byte_count are multiples of dsize.
 */
void mm_init(void *start, size_t byte_count)
{
    /* Place dummy footer at start of heap */
    *(word_t *) start = pack(wsize, true);
    /* Start heap on odd-word boundary */
    size_t start_bytes = (size_t) start + wsize;
    heap_start = (block_t *) start_bytes;
    /* Heap ends with dummy block.  Useful heap size reduced for two dummy blocks  */
    size_t start_block_size = byte_count - dsize;
    write_header(heap_start, start_block_size, false);
    write_footer(heap_start, start_block_size, false);
    heap_end = find_next(heap_start);
    /* Heap finishes with dummy header */
    write_header(heap_end, wsize, true);
    /* NEW: the whole heap is one free block, the only one on the list */
    free_root = NULL;
    insert_free(heap_start);
}

/*
 * Allocate space for payload of size bytes
 */
void *mm_malloc(size_t size)
{
    size_t asize;      // Allocated block size
    block_t *block;
    void *bp = NULL;

    if (size == 0) // Ignore spurious request
        return bp;

    // Adjust block size to include overhead and to meet alignment requirements
    asize = round_up(size + dsize, dsize);

    // Search the FREE list for a fit
    block = find_fit(asize);

    // If no fit is found, return NULL
    if (block == NULL)
        return bp;

    // Split if too large; this also takes the block off the free list
    split_block(block, asize);

    // Mark block as allocated
    size_t block_size = get_size(block);
    write_header(block, block_size, true);
    write_footer(block, block_size, true);

    bp = header_to_payload(block);
    return bp;
}


/* Free allocated block */
void mm_free(void *bp)
{
    if (bp == NULL)
        return;

    block_t *block = payload_to_header(bp);
    size_t size = get_size(block);

    // The block should be marked as allocated
    if (!get_alloc(block)) {
        fprintf(stderr, "ERROR.  Attempted to free unallocated block\n");
        exit(1);
    }

    // Mark the block as free
    write_header(block, size, false);
    write_footer(block, size, false);

    // Coalesce with free neighbours and put the result at the root (LIFO)
    coalesce_block(block);
}

/* Print every block in address order, then the free list in list order */
void mm_status(FILE *fp) {
    block_t *block = heap_start;
    while (block != heap_end) {
        fprintf(fp, "  Block address %p,  size = %zd, allocated = %s\n",
                block, get_size(block), get_alloc(block) ? "Y" : "N");
        block = find_next(block);
    }
    fprintf(fp, "  Free list from root:");
    for (block = free_root; block != NULL; block = get_next_free(block))
        fprintf(fp, " -> %p (size %zd)", block, get_size(block));
    fprintf(fp, " -> NULL\n");
}

/******** The remaining content below are helper and debug routines ********/


/*
 * Coalesce block with its free neighbours (same four cases as Lecture 15).
 * NEW: any free neighbour is first spliced out of the free list, and the
 * coalesced block is inserted at the root of the list (LIFO policy).
 */
static void coalesce_block(block_t *block)
{
    size_t size = get_size(block);

    block_t *block_next = find_next(block);
    block_t *block_prev = find_prev(block);

    bool prev_alloc = extract_alloc(*find_prev_footer(block));
    bool next_alloc = get_alloc(block_next);

    if (prev_alloc && next_alloc)              // Case 1
    {
        // No neighbour to merge
    }

    else if (prev_alloc && !next_alloc)        // Case 2
    {
        remove_free(block_next);               // splice out successor
        size += get_size(block_next);
        write_header(block, size, false);
        write_footer(block, size, false);
    }

    else if (!prev_alloc && next_alloc)        // Case 3
    {
        remove_free(block_prev);               // splice out predecessor
        size += get_size(block_prev);
        write_header(block_prev, size, false);
        write_footer(block_prev, size, false);
        block = block_prev;
    }

    else                                        // Case 4
    {
        remove_free(block_prev);               // splice out both
        remove_free(block_next);
        size += get_size(block_next) + get_size(block_prev);
        write_header(block_prev, size, false);
        write_footer(block_prev, size, false);
        block = block_prev;
    }

    insert_free(block);                        // LIFO: insert at the root
}


/*
 * block is a free block on the free list with size >= asize.
 * Take it off the list.  If the leftover part is at least min_block_size,
 * split it off as a new free block that takes block's place in the list.
 */
static void split_block(block_t *block, size_t asize)
{
    size_t block_size = get_size(block);

    if ((block_size - asize) >= min_block_size)
    {
        write_header(block, asize, true);
        write_footer(block, asize, true);

        block_t *block_next = find_next(block);
        write_header(block_next, block_size - asize, false);
        write_footer(block_next, block_size - asize, false);
        replace_free(block, block_next);
    }
    else
    {
        remove_free(block);
    }
}


/*
 * First fit over the FREE blocks only
 */
static block_t *find_fit(size_t asize)
{
    block_t *block;

    for (block = free_root; block != NULL; block = get_next_free(block))
    {
        if (asize <= get_size(block))
            return block;
    }
    return NULL; // no fit found
}

/*
 *****************************************************************************
 * NEW: explicit free-list helpers.  The next and prev pointers are stored   *
 * in the first two words of the payload of a free block.                    *
 *****************************************************************************
 */

static block_t *get_next_free(block_t *block)
{
    return *(block_t **) block->payload;
}

static block_t *get_prev_free(block_t *block)
{
    return *(block_t **) (block->payload + wsize);
}

static void set_next_free(block_t *block, block_t *next)
{
    *(block_t **) block->payload = next;
}

static void set_prev_free(block_t *block, block_t *prev)
{
    *(block_t **) (block->payload + wsize) = prev;
}

#ifndef ADDR_ORDER
/* LIFO insertion: the block becomes the new root. Constant time. */
static void insert_free(block_t *block)
{
    set_prev_free(block, NULL);
    set_next_free(block, free_root);
    if (free_root != NULL)
        set_prev_free(free_root, block);
    free_root = block;
}
#else
/*
 * Address-ordered insertion (compile with -DADDR_ORDER):
 * keep addr(prev) < addr(block) < addr(next).  Needs a search: linear time.
 */
static void insert_free(block_t *block)
{
    block_t *prev = NULL;
    block_t *next = free_root;
    while (next != NULL && next < block) {
        prev = next;
        next = get_next_free(next);
    }
    set_prev_free(block, prev);
    set_next_free(block, next);
    if (prev != NULL)
        set_next_free(prev, block);
    else
        free_root = block;
    if (next != NULL)
        set_prev_free(next, block);
}
#endif

/* Splice the block out of the list. Constant time (doubly linked). */
static void remove_free(block_t *block)
{
    block_t *prev = get_prev_free(block);
    block_t *next = get_next_free(block);
    if (prev != NULL)
        set_next_free(prev, next);
    else
        free_root = next;
    if (next != NULL)
        set_prev_free(next, prev);
}

/* new_block takes old_block's position in the list. Constant time. */
static void replace_free(block_t *old_block, block_t *new_block)
{
    block_t *prev = get_prev_free(old_block);
    block_t *next = get_next_free(old_block);
    set_prev_free(new_block, prev);
    set_next_free(new_block, next);
    if (prev != NULL)
        set_next_free(prev, new_block);
    else
        free_root = new_block;
    if (next != NULL)
        set_prev_free(next, new_block);
}

/*
 *****************************************************************************
 * The functions below are unchanged from mm-reference.c                     *
 *****************************************************************************
 */

static size_t round_up(size_t size, size_t n)
{
    return n * ((size + (n-1)) / n);
}

static word_t pack(size_t size, bool alloc)
{
    return alloc ? (size | alloc_mask) : size;
}

static size_t extract_size(word_t word)
{
    return (word & size_mask);
}

static size_t get_size(block_t *block)
{
    return extract_size(block->header);
}

static bool extract_alloc(word_t word)
{
    return (bool) (word & alloc_mask);
}

static bool get_alloc(block_t *block)
{
    return extract_alloc(block->header);
}

static void write_header(block_t *block, size_t size, bool alloc)
{
    block->header = pack(size, alloc);
}

static void write_footer(block_t *block, size_t size, bool alloc)
{
    word_t *footerp = header_to_footer(block);
    *footerp = pack(size, alloc);
}

static block_t *find_next(block_t *block)
{
    return (block_t *) ((unsigned char *) block + get_size(block));
}

static word_t *find_prev_footer(block_t *block)
{
    return &(block->header) - 1;
}

static block_t *find_prev(block_t *block)
{
    word_t *footerp = find_prev_footer(block);
    size_t size = extract_size(*footerp);
    return (block_t *) ((unsigned char *) block - size);
}

static block_t *payload_to_header(void *bp)
{
    return (block_t *) ((unsigned char *) bp - offsetof(block_t, payload));
}

static void *header_to_payload(block_t *block)
{
    return (void *) (block->payload);
}

static word_t *header_to_footer(block_t *block)
{
    return (word_t *) (block->payload + get_size(block) - dsize);
}
