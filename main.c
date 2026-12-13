#include<stdio.h>

int main(int arg_count, char **args) {

    for(int i = 0; i < arg_count; i++) {
        printf("%dth arg is %s.\n", i, args[i]);
    }

    printf("sssssssssss\n");
    return 0;
}