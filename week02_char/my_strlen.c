#include <stdio.h>

/*objective:develop a programme to calculate the lenth of string*/

size_t my_strlen1(const char *s) //用移动次数来计数
{
    //判空
    if(s==NULL)
    {
        return 0;
    }
    //定义计数变量
    size_t count=0;
    //循环读取+计数
    while((*s)!='\0')
    {
        count++;
        s++;
    }
    return count; 
}

size_t my_strlen2(const char *s) //首尾相减
{
    if(s==NULL)
    {
        return 0;
    }
    const char *p=s;   //定住首地址
    while((*s)!='\0')
    {
        s++;
    }
    size_t len=s-p;
    return len;
}

int main()
{
    //调用两个函数进行比对，确定正确性
    char str[]="";
    size_t len1=my_strlen1(str);
    size_t len2=my_strlen2(str);
    printf("lenth of str:%zu\n",len1);
    printf("lenth of str:%zu\n",len2);
    return 0;
}

//size_t相当于 "unsigned int" or "unsigned long"