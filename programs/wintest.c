int g_val=0x1234;
int*g_ptr=&g_val;
int g_arr[4]={10,20,30,40};
int*g_arrp=&g_arr[2];
int _start(void){return *g_ptr+*g_arrp;}
