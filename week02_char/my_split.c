#include <stdio.h>

int my_split(char *s,char sep,char *out[],int max)
{
    //判空 + 判容量：容量<=0 时不能写 out[0]，写之前必须挡掉
    if(s==NULL || out==NULL || max<=0)
    {
        printf("invalid input\n");
        return -1;
    }
    if(*s=='\0') return 0;
    int count=0;
    out[count]=s;//记录首地址
    count++;//数量为1才是段数起点
    //段数
    while(*s !='\0' && count<max)
    {
        if(*s==sep)//遇到分隔符，换成'\0'
        {
            (*s)='\0';
            s++;
            out[count]=s;//分隔符下一个才是要记录的地址
            count++;
        }
        else
        {
            s++;//普通字符直接走；
        }
    }
    return count;
}

int main() {
    char s1[] = "a,b,,c";
    char *out1[10];
    int n1 = my_split(s1, ',', out1, 10);
    printf("a,b,,c -> %d 段\n", n1);
    for(int i=0; i<n1; i++) printf("[%s] ", out1[i]);
    printf("\n");

    char s2[] = "";
    char *out2[10];
    int n2 = my_split(s2, ',', out2, 10);
    printf("\"\" -> %d 段\n", n2);

    char s3[] = "a,b,c,d";
    char *out3[2]; // 重点测试 max 限制
    int n3 = my_split(s3, ',', out3, 2);
    printf("限制2段 -> %d 段\n", n3);
    for(int i=0; i<n3; i++) printf("[%s] ", out3[i]); 
    // 预期输出：[a] [b,c,d]
    
    return 0;
}