#include <stdio.h>

char *my_strcpy(char *dst,const char *src)
{
        //判空：源和目的地都要判，只判一个另一个照样崩
    if(dst==NULL || src==NULL)
    {
        return 0;
    }
    //读源字符串
    //定住目的地首地址
    char *start=dst;
    while((*src)!='\0')
    {
        (*dst)=(*src);
        src++;
        dst++;
    }
    //结束符号
    *dst='\0';
    return start;
}

char *my_strncpy(char *dst,const char *src,size_t n)  //带限制的复制，最多复制n个字符
{
    if(dst==NULL || src==NULL)
    {
        return 0;
    }
    char *start=dst;
    //计数记录读取的字符个数
    size_t count=0;
    while(count<n && *src !='\0')
    {
        (*dst)=(*src);
        src++;
        dst++;
        count++;
    }
    //第二阶段，如果提前结束，剩余的补'\0'
    while (count <n)
    {
        *dst='\0';
        dst++;
        count++;
    }
    return start;
}

int main()
{
    const char str1[]="abc";
    char d1[10]="";
    const char str2[]="ab";
    char d2[10]="";
    my_strcpy(d1,str1);
    my_strncpy(d2,str2,5);
    printf("%s\n",str1);
    printf("%s\n",str2);
    return 0;
}