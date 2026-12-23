int *getArr()
{
    int arr[3]={1,2,3};
    return arr;
}
int main()
{
    int *p=getArr();
    //赋值验证
    int num1=p[0];
    int num2=p[1];
    int num3=p[2];
    return 0;
}