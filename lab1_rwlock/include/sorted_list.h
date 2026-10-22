#ifndef SORTED_LIST_H
#define SORTED_LIST_H

#include <stdbool.h>
#include <stddef.h>

typedef struct ListNode {
    int key;
    struct ListNode *next;
} ListNode;

typedef struct {
    ListNode *head;
    size_t size;
} SortedList;

void sorted_list_init(SortedList *list);

bool sorted_list_contains(const SortedList *list, int key);

bool sorted_list_insert(SortedList *list, int key);

bool sorted_list_remove(SortedList *list, int key);

bool sorted_list_is_valid(const SortedList *list);

void sorted_list_free(SortedList *list);

#endif
