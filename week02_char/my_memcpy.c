#include <stdio.h>

//类比函数memcpy的逻辑写函数

void *my_memcpy(void *dst,const void *src,size_t n)
{
    if(dst==NULL || src==NULL)
    {
        printf("invalid dst or src\n");
        return NULL;
    }
    //强转类型
    char *d=(char *)dst;
    const char *s=(const char *)src;
    //读源内容并拷贝
    for(size_t i=0;i<n;i++)
    {
        d[i]=s[i];
    }
    return dst;
}