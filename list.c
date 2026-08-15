/**
 * @file list.c
 * @brief Implementation of a sorted, doubly linked list of strings.
 *
 * CS 612: Computer Systems
 * Indian Institute of Technology Gandhinagar
 * Assignment 0: Linked list operations
 *
 * Read list.h first.  It states the contract and the six invariants that
 * every function below must preserve.  Replace each TODO with your own
 * code.  You may add static helper functions to this file.
 *
 * TODO: fill in your name and roll number
 * @author Nishtha Doshi 26250029 <nishtha.doshi@iitgn.ac.in>
 */

#include "list.h"
#include "harness.h"

#include <stdlib.h>
#include <string.h>

static void unlinkL(list_t *l, list_node_t *node) {
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        l->head = node->next;

    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        l->tail = node->prev;

    l->size--;
}

static void copyL(const char *value, char *buf, size_t bufsize) {
    if (buf == NULL || bufsize == 0)
        return;

    size_t len = strlen(value);
    size_t n;
    if (len < bufsize - 1)
        n = len;
    else
        n = bufsize - 1;
    memcpy(buf, value, n);
    buf[n] = '\0';
}

/**
 * @brief Allocates a new empty list.
 * @return the new list, or NULL if allocation failed
 */
list_t *list_new(void) {
    /* TODO: allocate a list_t and establish the empty-list invariants.
     * Remember that malloc can return NULL. */
    list_t *l = malloc(sizeof(list_t));
    if (l == NULL)
        return NULL;
    l->head = NULL;
    l->tail = NULL;
    l->size = 0;
    return l;
}

/**
 * @brief Frees all memory used by a list.
 * @param[in] l the list to free
 */
void list_free(list_t *l) {
    /* TODO: free every node and every string, then the list itself.
     * Be careful not to read a node after freeing it. */

    if (l == NULL)
        return;
    list_node_t *curr = l->head;
    while (curr != NULL) {
        list_node_t *nxt = curr->next;
        free(curr->value);
        free(curr);
        curr = nxt;
    }
    free(l);
}

/**
 * @brief Inserts a copy of `s` into the list, preserving sorted order.
 * @param[in] l the list to insert into
 * @param[in] s the string to copy and insert
 * @return true on success, false on bad arguments or allocation failure
 */
bool list_insert(list_t *l, const char *s) {
    /* TODO: allocate a node and a copy of the string, find the insertion
     * point, and splice the node in.  If either allocation fails, leave the
     * list unchanged and leak nothing.  Do not forget to update head, tail
     * and size. */

    if (l == NULL || s == NULL) {
        return false;
    }
    list_node_t *newNode = malloc(sizeof(list_node_t));
    if (newNode == NULL)
        return false;

    size_t len = strlen(s);
    char *cpy = malloc(len + 1);
    if (cpy == NULL) {
        free(newNode);
        return false;
    }
    memcpy(cpy, s, len + 1);
    newNode->value = cpy;

    list_node_t *curr = l->head;
    while (curr != NULL && strcmp(curr->value, s) <= 0) {
        curr = curr->next;
    }

    if (curr == NULL) {
        newNode->next = NULL;
        newNode->prev = l->tail;
        if (l->tail != NULL)
            l->tail->next = newNode;
        else
            l->head = newNode;

        l->tail = newNode;
    } else {
        newNode->next = curr;
        newNode->prev = curr->prev;
        if (curr->prev != NULL) {
            curr->prev->next = newNode;

        } else
            l->head = newNode;

        curr->prev = newNode;
    }
    l->size++;
    return true;
}

/**
 * @brief Removes the first (smallest) element.
 * @param[in]  l       the list to remove from
 * @param[out] buf     output buffer, or NULL to discard the value
 * @param[in]  bufsize size of `buf` in bytes
 * @return true if an element was removed, false otherwise
 */
bool list_remove_head(list_t *l, char *buf, size_t bufsize) {
    /* TODO: unlink the first node, copy its value into buf if buf is
     * non-NULL, then free the node and its string.  Write at most bufsize
     * bytes into buf, including the terminating '\0'. */
    if (l == NULL || l->head == NULL) {
        return false;
    }

    list_node_t *temp = l->head;
    copyL(temp->value, buf, bufsize);
    unlinkL(l, temp);
    free(temp->value);
    free(temp);
    return true;
}

/**
 * @brief Removes the last (largest) element.
 * @param[in]  l       the list to remove from
 * @param[out] buf     output buffer, or NULL to discard the value
 * @param[in]  bufsize size of `buf` in bytes
 * @return true if an element was removed, false otherwise
 */
bool list_remove_tail(list_t *l, char *buf, size_t bufsize) {
    /* TODO: as above, but at the other end, and still in O(1) time. */
    if (l == NULL || l->tail == NULL)
        return false;

    list_node_t *temp = l->tail;
    copyL(temp->value, buf, bufsize);
    unlinkL(l, temp);
    free(temp->value);
    free(temp);

    return true;
}

/**
 * @brief Removes every element whose value equals `s`.
 * @param[in] l the list to remove from
 * @param[in] s the value to remove
 * @return the number of elements removed
 */
size_t list_remove_all(list_t *l, const char *s) {
    /* TODO: walk the list once and unlink every matching node.  Take care
     * when the node you are removing is the head, the tail, or both. */
    if (l == NULL || s == NULL) {
        return 0;
    }

    size_t cnt = 0;
    list_node_t *temp = l->head;
    while (temp != NULL) {
        list_node_t *nxt = temp->next;
        if (strcmp(temp->value, s) == 0) {
            unlinkL(l, temp);
            free(temp->value);
            free(temp);
            cnt++;
        }
        temp = nxt;
    }
    return cnt;
}

/**
 * @brief Removes duplicates, keeping one element of each distinct value.
 * @param[in] l the list to deduplicate
 * @return the number of elements removed
 */
size_t list_dedup(list_t *l) {
    /* TODO: because the list is sorted, equal values are adjacent.  One
     * pass is enough. */

    if (l == NULL)
        return 0;

    size_t cnt = 0;
    list_node_t *temp = l->head;
    while (temp != NULL && temp->next != NULL) {
        if (strcmp(temp->value, temp->next->value) == 0) {
            list_node_t *dup = temp->next;
            unlinkL(l, dup);
            free(dup->value);
            free(dup);
            cnt++;
        } else
            temp = temp->next;
    }
    return cnt;
}

/**
 * @brief Finds the position of the first element equal to `s`.
 * @param[in]  l     the list to search
 * @param[in]  s     the value to look for
 * @param[out] index where to store the position, or NULL to ignore it
 * @return true if a matching element was found, false otherwise
 */
bool list_find(list_t *l, const char *s, size_t *index) {
    /* TODO: walk from the head, counting positions.  Write to *index only
     * when you return true and index is non-NULL. */
    if (l == NULL || s == NULL)
        return false;
    size_t i = 0;
    list_node_t *temp = l->head;
    while (temp != NULL) {
        if (strcmp(temp->value, s) == 0) {
            if (index != NULL)
                *index = i;
            return true;
        }
        temp = temp->next;
        i++;
    }

    return false;
}

/**
 * @brief Returns the number of elements in the list.
 * @param[in] l the list to examine
 * @return the number of elements
 */
size_t list_size(list_t *l) {
    /* TODO: this must be O(1).  Do not walk the list. */
    if (l == NULL)
        return 0;
    else
        return l->size;
}

/**
 * @brief Merges all elements of `src` into `dst`, preserving sorted order.
 * @param[in,out] dst the list that receives the elements
 * @param[in,out] src the list whose elements are moved out
 * @return true on success, false on bad arguments
 */
bool list_merge(list_t *dst, list_t *src) {
    /* TODO: relink the existing nodes of src into dst.  You may not call
     * malloc or free here, and you may not copy any string; the test
     * program will stop you if you try.  Leave src as a valid empty list. */

    if (dst == NULL || src == NULL || dst == src)
        return false;

    list_node_t *d = dst->head;
    list_node_t *s = src->head;

    list_node_t *newHead = NULL;
    list_node_t *newTail = NULL;

    while (d != NULL && s != NULL) {
        list_node_t *temp;
        if (strcmp(d->value, s->value) <= 0) {
            temp = d;
            d = d->next;
        } else {
            temp = s;
            s = s->next;
        }

        temp->prev = newTail;
        if (newTail != NULL) {
            newTail->next = temp;
        } else
            newHead = temp;
        newTail = temp;
    }

    list_node_t *rest = (d != NULL) ? d : s;

    while (rest != NULL) {
        rest->prev = newTail;
        if (newTail != NULL)
            newTail->next = rest;
        else
            newHead = rest;

        newTail = rest;
        rest = rest->next;
    }

    if (newTail != NULL)
        newTail->next = NULL;

    dst->head = newHead;
    dst->tail = newTail;
    dst->size = dst->size + src->size;

    src->head = NULL;
    src->tail = NULL;
    src->size = 0;

    return true;
}
