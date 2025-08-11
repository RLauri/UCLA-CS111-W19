#include <string.h>
#include <stdio.h>
#include <sched.h>
#include <stdlib.h>

#include "SortedList.h"

/**
 * SortedList_length ... count elements in a sorted list
 *	While enumeratign list, it checks all prev/next pointers
 *
 * @param SortedList_t *list ... header for the list
 *
 * @return int number of elements in list (excluding head)
 *	   -1 if the list is corrupted
 */
int SortedList_length(SortedList_t *list)
{
    int counter;
    counter = 0;
    SortedListElement_t *head, *tail, *prevElement;
    head = list;
    if (head->key != NULL || head->next == NULL || head->prev == NULL)
        return -1;
    else if (head->prev == head && head->next == head)
        return 0;
    else
    {
        tail = head->prev;
        prevElement = tail;
    }

    while (1)
    {
        if (list->prev != prevElement)
            return -1;
        else
            prevElement = list;
        if (list->next == NULL)
            return -1;
        else if (list->next == head)
            return counter;
        else
        {
            counter++;
            // critical section
            if (opt_yield & LOOKUP_YIELD)
                sched_yield();
            list = list->next;
        }
    }
}

/**
 * SortedList_lookup ... search sorted list for a key
 *
 *	The specified list will be searched for an
 *	element with the specified key.
 *
 * @param SortedList_t *list ... header for the list
 * @param const char * key ... the desired key
 *
 * @return pointer to matching element, or NULL if none is found
 */
SortedListElement_t *SortedList_lookup(SortedList_t *list, const char *key)
{
    if (list == NULL)
    {
        // fprintf(stderr, "1\n");
        return NULL;
    }
    else if (list->next == list || list->prev == list)
    {
        // fprintf(stderr, "2\n");
        return NULL;
    }
    SortedListElement_t* head;
    head = list;
    list = list->next;
    while (list != head)
    {
        if (strcmp(list->key, key) == 0)
            return list;
        else if (list->next == NULL)
        {
            // fprintf(stderr, "3\n");
            return NULL;
        }
        else
        {
            if (opt_yield & LOOKUP_YIELD)
                sched_yield();
            list = list->next;
        }
    }
    // fprintf(stderr, "4\n");
    return NULL;
}

/**
 * SortedList_delete ... remove an element from a sorted list
 *
 *	The specified element will be removed from whatever
 *	list it is currently in.
 *
 *	Before doing the deletion, we check to make sure that
 *	next->prev and prev->next both point to this node
 *
 * @param SortedListElement_t *element ... element to be removed
 *
 * @return 0: element deleted successfully, 1: corrtuped prev/next pointers
 *
 */
int SortedList_delete( SortedListElement_t *element) 
{
    if (element == NULL)
        return 1;
    else if (element->prev == NULL || element->next == NULL)
        return 1;
    else if (element->prev->next != element || element->next->prev != element)
        return 1;
    else 
    {
        if (opt_yield & DELETE_YIELD)
            sched_yield();
        element->prev->next = element->next;
        element->next->prev = element->prev;
        // free(element);
        return 0;
    }
}

/**
 * SortedList_insert ... insert an element into a sorted list
 *
 *	The specified element will be inserted in to
 *	the specified list, which will be kept sorted
 *	in ascending order based on associated keys
 *
 * @param SortedList_t *list ... header for the list
 * @param SortedListElement_t *element ... element to be added to the list
 */
void SortedList_insert(SortedList_t *list, SortedListElement_t *element)
{
    if (list == NULL || list->next == NULL || list->prev == NULL)
        return;
    else if (list->next == list)
    {
        if (opt_yield & INSERT_YIELD)
            sched_yield();
        list->next = element;
        list->prev = element;
        element->prev = list;
        element->next = list;
        return;
    }
    SortedListElement_t *head = list;
    list = list->next;

    while (list != head)
    {
        if (strcmp(list->key, element->key) < 0)
        {
            list = list->next;
            continue;
        }
        else
        {
            break;
        }
    }

    if (opt_yield & INSERT_YIELD)
        sched_yield();

    list->prev->next = element;
    element->prev = list->prev;
    element->next = list;
    list->prev = element;
    return;
}