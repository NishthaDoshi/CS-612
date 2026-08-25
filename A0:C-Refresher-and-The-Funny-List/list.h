/**
 * @file list.h
 * @brief Interface for a sorted, doubly linked list of strings.
 *
 * CS 612: Computer Systems
 * Indian Institute of Technology Gandhinagar
 * Assignment 0 : Linked list operations
 *
 * TODO: fill in your name and roll number
 * @author Nishtha Doshi 26250029 <nishtha.doshi@iitgn.ac.in>
 */

#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include <stddef.h>

/************** Data structure declarations ****************/

/**
 * @brief One element of the list.
 *
 * Do not change this struct.
 */
typedef struct list_node {
    /**
     * @brief Pointer to a NUL-terminated string owned by this node.
     *
     * The memory for this string is allocated when the element is inserted
     * and must be freed when the element is removed.  A node never shares
     * its string with the caller or with another node.
     */
    char *value;

    /** @brief Next element, or NULL if this is the last element. */
    struct list_node *next;

    /** @brief Previous element, or NULL if this is the first element. */
    struct list_node *prev;
} list_node_t;

/**
 * @brief A sorted, doubly linked list.
 *
 * Do not change this struct.  Every function you write must preserve the
 * following six invariants.  The test program checks all of them after
 * every operation.
 *
 *   I1. `size` equals the number of nodes reachable from `head` via `next`.
 *   I2. `head == NULL` if and only if `tail == NULL`, and this holds if and
 *       only if `size == 0`.
 *   I3. `head->prev == NULL` and `tail->next == NULL`.
 *   I4. For every node `n` with `n->next != NULL`, `n->next->prev == n`;
 *       and for every node `n` with `n->prev != NULL`, `n->prev->next == n`.
 *   I5. Values are in non-decreasing order under `strcmp`: for consecutive
 *       nodes `n` and `n->next`, `strcmp(n->value, n->next->value) <= 0`.
 *   I6. Every `value` is a separately allocated, NUL-terminated copy.  No two
 *       nodes share a string, and no node points at a caller's string.
 */
typedef struct {
    /** @brief First (smallest) element, or NULL if the list is empty. */
    list_node_t *head;
    /** @brief Last (largest) element, or NULL if the list is empty. */
    list_node_t *tail;
    /** @brief Number of elements currently in the list. */
    size_t size;
} list_t;

/************** Operations on the list ************************/

/**
 * @brief Allocates a new empty list.
 *
 * Runs in O(1) time.
 *
 * @return the new list, or NULL if allocation failed
 */
list_t *list_new(void);

/**
 * @brief Frees all memory used by a list.
 *
 * Frees every node, every string, and the list structure itself.  Does
 * nothing if `l` is NULL.
 *
 * @param[in] l the list to free
 */
void list_free(list_t *l);

/**
 * @brief Inserts a copy of `s` into the list, preserving sorted order.
 *
 * This function allocates a new node and a separate copy of `s`.  The list
 * never points at the caller's string.  Duplicate values are permitted; a
 * new element equal to existing ones may be placed anywhere among them.
 *
 * Runs in O(n) time.
 *
 * @param[in] l the list to insert into
 * @param[in] s the string to copy and insert
 *
 * @return true if the insertion succeeded
 * @return false if `l` is NULL, `s` is NULL, or allocation failed.  On
 *         failure the list must be left exactly as it was, with no memory
 *         leaked.
 */
bool list_insert(list_t *l, const char *s);

/**
 * @brief Removes the first (smallest) element.
 *
 * If removal succeeds and `buf` is non-NULL, copies up to `bufsize - 1`
 * characters of the removed string into `buf` and writes a terminating
 * '\0'.  Nothing is written outside the first `bufsize` bytes of `buf`.
 * The removed node and its string are freed before returning.
 *
 * Runs in O(1) time.
 *
 * @param[in]  l       the list to remove from
 * @param[out] buf     output buffer, or NULL to discard the value
 * @param[in]  bufsize size of `buf` in bytes
 *
 * @return true if an element was removed
 * @return false if `l` is NULL or empty
 */
bool list_remove_head(list_t *l, char *buf, size_t bufsize);

/**
 * @brief Removes the last (largest) element.
 *
 * Behaves exactly like list_remove_head() except that it removes the last
 * element.  Runs in O(1) time; this is why the list keeps a `tail` pointer.
 *
 * @param[in]  l       the list to remove from
 * @param[out] buf     output buffer, or NULL to discard the value
 * @param[in]  bufsize size of `buf` in bytes
 *
 * @return true if an element was removed
 * @return false if `l` is NULL or empty
 */
bool list_remove_tail(list_t *l, char *buf, size_t bufsize);

/**
 * @brief Removes every element whose value equals `s`.
 *
 * Equality is `strcmp(value, s) == 0`.  Every removed node and its string
 * are freed.
 *
 * Runs in O(n) time.
 *
 * @param[in] l the list to remove from
 * @param[in] s the value to remove
 *
 * @return the number of elements removed, or 0 if `l` or `s` is NULL
 */
size_t list_remove_all(list_t *l, const char *s);

/**
 * @brief Removes duplicates, keeping one element of each distinct value.
 *
 * Runs in O(n) time.  You may rely on the list being sorted.
 *
 * @param[in] l the list to deduplicate
 *
 * @return the number of elements removed, or 0 if `l` is NULL
 */
size_t list_dedup(list_t *l);

/**
 * @brief Finds the position of the first element equal to `s`.
 *
 * Positions are counted from 0 at the head.  `*index` is written only when
 * the function returns true.  This function allocates no memory.
 *
 * Runs in O(n) time.
 *
 * @param[in]  l     the list to search
 * @param[in]  s     the value to look for
 * @param[out] index where to store the position, or NULL to ignore it
 *
 * @return true if a matching element was found
 * @return false if `l` is NULL, `s` is NULL, or no element matches
 */
bool list_find(list_t *l, const char *s, size_t *index);

/**
 * @brief Returns the number of elements in the list.
 *
 * Runs in O(1) time.  This function allocates no memory.
 *
 * @param[in] l the list to examine
 *
 * @return the number of elements, or 0 if `l` is NULL
 */
size_t list_size(list_t *l);

/**
 * @brief Merges all elements of `src` into `dst`, preserving sorted order.
 *
 * The existing nodes of `src` are moved into `dst` by relinking them.  This
 * function must not call malloc or free, and must not copy any string: it
 * only rearranges `next` and `prev` pointers and updates the two list
 * structures.  The test program enforces this.
 *
 * On success `src` is left as a valid empty list.  It is not freed, and the
 * caller remains responsible for freeing it.
 *
 * Runs in O(n + m) time, where n and m are the two list lengths.
 *
 * @param[in,out] dst the list that receives the elements
 * @param[in,out] src the list whose elements are moved out
 *
 * @return true if the merge succeeded
 * @return false if `dst` is NULL, `src` is NULL, or `dst == src`.  In that
 *         case neither list is modified.
 */
bool list_merge(list_t *dst, list_t *src);

#endif /* LIST_H */
