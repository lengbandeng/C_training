#include <stdio.h>
#include <stdlib.h>
/*
objective : use scanf safely with its return value
*/
int main()
{
    int num;
    printf("Enter a num\n");
    int res=scanf("%d",&num);  //scanf返回读到的对应变量个数
    while(res!=1)
    {
        int ch;
        while((ch=getchar())!='\n');//清空缓冲区
        printf("invalid input,try again\n");
        res=scanf("%d",&num);
    }
    printf("successfully enter %d\n",num);
    return 0;
}

