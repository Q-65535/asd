#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"
void grow_array(void* arr, int element_size) {
    Generic_Array* generic_arr = (Generic_Array*) arr;

    int enlarged_capacity = (generic_arr->capacity+1)*2;
    void* data = realloc(generic_arr->items, enlarged_capacity * element_size);
    if (data == NULL) {
        printf("Unable to realloc when trying to enlarge the pointer array.\n");
    }
    generic_arr->items = data;
    generic_arr->capacity = enlarged_capacity;
}