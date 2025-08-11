#include <stdio.h>

int main(int argc, char** argv) 
{
    char test[260];
    int i;
    for (i = 0; i != 256; i++)
    {
        test[i] = i;
        fprintf(stdout, "%c", test[i]);
        
    }
    fprintf(stdout, "\n");
        
}