#include <pager.h>
int main(void){
 aurora_pager_t p={0,0,22};
 for(uint32_t i=0;i<21;i++)if(aurora_pager_feed(&p,'\n'))return 1;
 if(!aurora_pager_feed(&p,'\n')||p.column||p.rows!=22)return 2;
 p.rows=0;p.limit=1;
 for(uint32_t i=0;i<79;i++)if(aurora_pager_feed(&p,'x'))return 3;
 if(!aurora_pager_feed(&p,'x')||p.column)return 4;
 p.rows=0;if(!aurora_pager_feed(&p,'\n'))return 5;
 if(aurora_pager_text(0)!='.'||aurora_pager_text(255)!='.'||aurora_pager_text('\b')!='.'||aurora_pager_text('\r')||aurora_pager_text('\t')!=' '||aurora_pager_text('\n')!='\n'||aurora_pager_text('A')!='A')return 6;
 return 0;
}
