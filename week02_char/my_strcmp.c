#include <stdio.h>

/*objective:比较数组内容，完全一样返回0，否则-1或1*/
int my_strcmp(const char *s1,const char *s2)
{
    if(s1==NULL || s2==NULL)
    {
        return -1;
    }
    while( (*s1) !='\0' && (*s1)==(*s2))
    {
        s1++;
        s2++;
    }
    if(*s1==*s2)
    {
        return 0;//完全相等
    }
    else if(*s1 < *s2)
    {
        return -1;//第一个的字符串比较短 or 字符不相同时,前一个比较小
    }
    else
    {
        return 1;//第一个字符串比较长 or 字符不相同时,前一个比较大
    }
}