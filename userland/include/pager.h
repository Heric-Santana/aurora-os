#ifndef AURORA_PAGER_H
#define AURORA_PAGER_H
#include <stdint.h>
typedef struct{uint32_t column,rows,limit;} aurora_pager_t;
/* Match the VGA driver's newline and automatic wrap behavior. */
static inline int aurora_pager_feed(aurora_pager_t*p,char c){
 if(c=='\n'){p->column=0;p->rows++;}
 else if(++p->column==80u){p->column=0;p->rows++;}
 return p->rows>=p->limit;
}
/* Keep file control bytes from moving the cursor unpredictably. */
static inline char aurora_pager_text(uint8_t c){
 if(c=='\r')return 0;
 if(c=='\n')return '\n';
 if(c=='\t')return ' ';
 return c>=32u&&c<=126u?(char)c:'.';
}
#endif
