/*
 * LuminaOS List Implementation
 * Simple doubly-linked list
 */

#ifndef __LIST_H
#define __LIST_H

#include <stddef.h>

/*
 * List node structure
 */
typedef struct list_node {
    struct list_node *prev;
    struct list_node *next;
} list_t;

/*
 * Initialize a list head
 */
static inline void INIT_LIST_HEAD(list_t *list) {
    list->prev = list;
    list->next = list;
}

/*
 * Check if list is empty
 */
static inline bool list_empty(const list_t *list) {
    return list->next == list;
}

/*
 * Check if this is the only entry in list
 */
static inline bool list_is_singular(const list_t *list) {
    return !list_empty(list) && list->prev == list->next;
}

/*
 * Insert a node between prev and next
 */
static inline void __list_add(list_t *node, list_t *prev, list_t *next) {
    next->prev = node;
    node->next = next;
    node->prev = prev;
    prev->next = node;
}

/*
 * Add node to the head of the list
 */
static inline void list_add(list_t *node, list_t *head) {
    __list_add(node, head, head->next);
}

/*
 * Add node to the tail of the list
 */
static inline void list_add_tail(list_t *node, list_t *head) {
    __list_add(node, head->prev, head);
}

/*
 * Delete a node from the list
 */
static inline void list_del(list_t *node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = NULL;
    node->next = NULL;
}

/*
 * Replace old node with new node
 */
static inline void list_replace(list_t *old, list_t *node) {
    node->prev = old->prev;
    node->next = old->next;
    old->prev->next = node;
    old->next->prev = node;
}

/*
 * Replace with head/tail initialization
 */
static inline void list_replace_init(list_t *old, list_t *node) {
    list_replace(old, node);
    INIT_LIST_HEAD(old);
}

/*
 * Move node to the head of the list
 */
static inline void list_move(list_t *node, list_t *head) {
    list_del(node);
    list_add(node, head);
}

/*
 * Move node to the tail of the list
 */
static inline void list_move_tail(list_t *node, list_t *head) {
    list_del(node);
    list_add_tail(node, head);
}

/*
 * Check if node is in the list
 */
static inline bool list_in_list(list_t *node) {
    return node->prev != NULL || node->next != NULL;
}

/*
 * Get entry from list
 */
#define list_entry(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

/*
 * Get first entry from list
 */
#define list_first_entry(head, type, member) \
    list_entry((head)->next, type, member)

/*
 * Get last entry from list
 */
#define list_last_entry(head, type, member) \
    list_entry((head)->prev, type, member)

/*
 * Iterate over list
 */
#define list_for_each(pos, head) \
    for (pos = (head)->next; pos != (head); pos = pos->next)

/*
 * Iterate over list in reverse
 */
#define list_for_each_prev(pos, head) \
    for (pos = (head)->prev; pos != (head); pos = pos->prev)

/*
 * Iterate over list safely (allows deletion)
 */
#define list_for_each_safe(pos, n, head) \
    for (pos = (head)->next, n = pos->next; pos != (head); \
         pos = n, n = pos->next)

/*
 * Iterate over list entry
 */
#define list_for_each_entry(pos, head, member) \
    for (pos = list_entry((head)->next, typeof(*pos), member); \
         &pos->member != (head); \
         pos = list_entry(pos->member.next, typeof(*pos), member))

/*
 * Iterate over list entry in reverse
 */
#define list_for_each_entry_prev(pos, head, member) \
    for (pos = list_entry((head)->prev, typeof(*pos), member); \
         &pos->member != (head); \
         pos = list_entry(pos->member.prev, typeof(*pos), member))

/*
 * Iterate over list entry safely
 */
#define list_for_each_entry_safe(pos, n, head, member) \
    for (pos = list_entry((head)->next, typeof(*pos), member), \
         n = list_entry(pos->member.next, typeof(*pos), member); \
         &pos->member != (head); \
         pos = n, n = list_entry(n->member.next, typeof(*pos), member))

#endif /* __LIST_H */
