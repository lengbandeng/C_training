#include <stdio.h>

void c()
{
    int *p=NULL;
    *p=1;
}

void b()
{
    c();
}

void a()
{
    int var1=100;
    b();
}



int main()
{
    a();
    return 0;
}