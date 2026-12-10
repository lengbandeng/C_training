#include <stdio.h>
#include <ctype.h>

void to_upper(char *s)
{   
    if(s==NULL)
    {
        return;
    }
    int i=0;
    while(s[i] !='\0')
    {
        if(islower(s[i]))
        {
            s[i]=toupper(s[i]);
        }
        i++;
    }
    return;
}

void to_lower(char *s)
{
    if(s==NULL)
    {
        return;
    }
    int i=0;
    while(s[i] !='\0')
    {
        if(isupper(s[i]))
        {
            s[i]=tolower(s[i]);
        }
        i++;
    }
    return; 
}

void to_upper2(char *s)
{
    if(s==NULL)
    {
        return;
    }
    int i=0;
    while(s[i] !='\0')
    {
        if(s[i] >='a' && s[i]<='z')
        {
            s[i]=s[i]-32;
        }
        i++;
    }
    return;
}

void to_lower2(char *s)
{
    if(s==NULL)
    {
        return;
    }
    int i=0;
    while(s[i] !='\0')
    {
        if(s[i] >='A' && s[i]<='Z')
        {
            s[i]=s[i]+32;
        }
        i++;
    }
    return;
}

int main()
{
    char str1[] = "AbC123";
    char str2[] = "AbC123";

    to_upper(str1);
    to_lower(str2);

    printf("%s\n", str1); // 预期 "ABC123"
    printf("%s\n", str2); // 预期 "abc123"

    return 0;
}