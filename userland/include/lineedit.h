#ifndef AURORA_LINEEDIT_H
#define AURORA_LINEEDIT_H
#include <stdint.h>
typedef struct{char text[128];uint32_t length,cursor;} aurora_editor_t;
static inline int line_insert(aurora_editor_t*e,char ch){
 if(e->length>=127u)return 0;
 for(uint32_t i=e->length;i>e->cursor;i--)e->text[i]=e->text[i-1u];
 e->text[e->cursor++]=ch;e->text[++e->length]=0;return 1;
}
static inline int line_delete(aurora_editor_t*e){
 if(e->cursor>=e->length)return 0;
 for(uint32_t i=e->cursor;i+1u<e->length;i++)e->text[i]=e->text[i+1u];
 e->text[--e->length]=0;return 1;
}
#endif
