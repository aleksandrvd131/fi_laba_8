#include "allocator.h"
#include "list.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

static long long date_to_jdn(int day, int month, int year) {
    long long a = (14 - month) / 12;
    long long y = (long long)year + 4800 - a;
    long long m = (long long)month + 12 * a - 3;

    return day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}
long long calculate_age_in_days(char const *birthday) {
    int day = 0, month = 0, year = 0;
    if (birthday == NULL || sscanf(birthday, "%d.%d.%d", &day, &month, &year) != 3) {
        return 0;
    }

    time_t now = time(NULL);
    struct tm *tm_now = localtime(&now);
    if (tm_now == NULL) {
        return 0;
    }

    long long today_jdn = date_to_jdn(tm_now->tm_mday, tm_now->tm_mon + 1, tm_now->tm_year + 1900);
    long long bday_jdn = date_to_jdn(day, month, year);

    return today_jdn - bday_jdn;
}

int list_init(doubly_linked_list *list, allocator_context allocator) {
    if (list == NULL) {
        return 1;
    }
    if (allocator == NULL) {
        return 1;
    }
    list->allocator = allocator;
    list->head = NULL;
    list->size = 0;
    list->tail = NULL;

    return 0;
}

int list_add_sorted(doubly_linked_list *list, person_record const *record) {
    if (list == NULL) {
        return 1;
    }
    if (list->allocator == NULL) {
        return 1;
    }
    if (record == NULL) {
        return 1;
    }
    allocator_block raw_node = NULL;
    if (allocator_malloc(list->allocator, sizeof(list_node), &raw_node) != 0) {
        return 2;
    }
    list_node *new_node = (list_node *)raw_node;
    new_node->data = *record;
    new_node->next = NULL;
    new_node->prev = NULL;
    list_node *cur = list->head;
    while (cur != NULL && cur->data.age_days >= new_node->data.age_days) {
        cur = cur->next;
    }
    if (list->head == NULL) {
        // список был пуст
        list->head = new_node;
        list->tail = new_node;
    } else if (cur == list->head) {
        // вставка в самое начало
        new_node->next = list->head;
        list->head->prev = new_node;
        list->head = new_node;
    } else if (cur == NULL) {
        // вставка в самый конец
        new_node->prev = list->tail;
        list->tail->next = new_node;
        list->tail = new_node;
    } else {
        // вставка в середину
        new_node->prev = cur->prev;
        new_node->next = cur;
        cur->prev->next = new_node;
        cur->prev = new_node;
    }
    list->size++;

    return 0;
}

size_t list_remove_by_id(doubly_linked_list *list, unsigned long long id) {
    if (list == NULL)
        return 0;

    size_t removed = 0;
    list_node *cur = list->head;

    while (cur != NULL) {
        list_node *next_node = cur->next;

        if (cur->data.id == id) {
            if (cur->prev != NULL) {
                cur->prev->next = cur->next;
            } else {
                list->head = cur->next;
            }

            if (cur->next != NULL) {
                cur->next->prev = cur->prev;
            } else {
                list->tail = cur->prev;
            }

            allocator_free(list->allocator, (allocator_block *)&cur);
            list->size--;
            removed++;
        }

        cur = next_node;
    }

    return removed;
}

void list_print(doubly_linked_list const *list) {
    printf("%lu\n", list->size);
    list_node *cur = list->head;
    while (cur != NULL) {
        printf("%llu %s %s %s %lld \n", cur->data.id, cur->data.name, cur->data.surname, cur->data.birthday, cur->data.age_days);
        cur = cur->next;
    }
}
void list_clear(doubly_linked_list *list) {
    if (list == NULL) {
        return;
    }

    list_node *cur = list->head;
    while (cur != NULL) {
        list_node *next_node = cur->next; // запоминаем соседа до освобождения cur

        allocator_free(list->allocator, (allocator_block *)&cur); // освобождаем текущий узел

        cur = next_node; // переходим к следующему
    }

    // В конце список пуст, сбрасывание всё в исходное состояние
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}
