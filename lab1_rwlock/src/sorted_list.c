#include "sorted_list.h"

#include <stdio.h>
#include <stdlib.h>

static ListNode **find_link(SortedList *list, int key)
{
    ListNode **link = &list->head;
    while (*link != NULL && (*link)->key < key) {
        link = &(*link)->next;
    }
    return link;
}

void sorted_list_init(SortedList *list)
{
    list->head = NULL;
    list->size = 0;
}

bool sorted_list_contains(const SortedList *list, int key)
{
    const ListNode *node = list->head;
    while (node != NULL && node->key < key) {
        node = node->next;
    }
    return node != NULL && node->key == key;
}

bool sorted_list_insert(SortedList *list, int key)
{
    ListNode **link = find_link(list, key);
    if (*link != NULL && (*link)->key == key) {
        return false;
    }
    ListNode *node = malloc(sizeof(*node));
    if (node == NULL) {
        fprintf(stderr, "sorted_list_insert: out of memory\n");
        exit(EXIT_FAILURE);
    }
    node->key = key;
    node->next = *link;
    *link = node;
    list->size++;
    return true;
}

bool sorted_list_remove(SortedList *list, int key)
{
    ListNode **link = find_link(list, key);
    if (*link == NULL || (*link)->key != key) {
        return false;
    }
    ListNode *victim = *link;
    *link = victim->next;
    free(victim);
    list->size--;
    return true;
}

bool sorted_list_is_valid(const SortedList *list)
{
    size_t count = 0;
    const ListNode *node = list->head;
    while (node != NULL) {
        if (node->next != NULL && node->next->key <= node->key) {
            return false;
        }
        count++;
        node = node->next;
    }
    return count == list->size;
}

void sorted_list_free(SortedList *list)
{
    ListNode *node = list->head;
    while (node != NULL) {
        ListNode *next = node->next;
        free(node);
        node = next;
    }
    list->head = NULL;
    list->size = 0;
}
