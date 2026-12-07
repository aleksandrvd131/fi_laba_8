#ifndef LIST_H
#define LIST_H

#include "allocator.h"
#include <stddef.h>

typedef struct {
    unsigned long long id;
    char name[11];     // до 10 значащих символов + '\0'
    char surname[16];  // до 15 значащих символов + '\0'
    char birthday[11]; // "dd.mm.yyyy" + '\0'
    long long age_days;
} person_record;

typedef struct list_node {
    person_record data;
    struct list_node *prev;
    struct list_node *next;
} list_node;

typedef struct {
    allocator_context allocator; // менеджер памяти
    list_node *head;
    list_node *tail;
    size_t size;
} doubly_linked_list;

long long calculate_age_in_days(char const *birthday_str);

int list_init(doubly_linked_list *list, allocator_context allocator);
int list_add_sorted(doubly_linked_list *list, person_record const *record);
size_t list_remove_by_id(doubly_linked_list *list, unsigned long long id);
void list_print(doubly_linked_list const *list);
void list_clear(doubly_linked_list *list);

#endif // LIST_H
