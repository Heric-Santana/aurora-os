#include <aurora.h>
uint32_t aurora_strlen(const char*s){uint32_t n=0;if(!s)return 0;while(s[n])n++;return n;}
int aurora_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
void aurora_memset(void*dst,uint8_t v,uint32_t n){uint8_t*d=(uint8_t*)dst;while(n--)*d++=v;}
