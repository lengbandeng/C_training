#include <stdio.h>

int my_atoi(const char *s)
{   if(s==NULL)
    {
        printf("invalid input\n");
        return -1;
    }
    //跳过空格（空格可能不止一处）
    while(*s==' ')
    {
        s++;
    }
    int sign=1;//符号位
    if(*s=='-')
    {
        sign=-1;
        s++;
    }
    else if(*s=='+')
    {
        s++;
    }
    //转化
    int result=0;
    while(*s >='0' && *s <='9')//要循环，不然数字被割断
    {
        result=result*10 +(*s-'0');
        s++;
    }
    return sign*result;
}