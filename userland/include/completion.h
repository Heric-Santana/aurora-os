#ifndef AURORA_COMPLETION_H
#define AURORA_COMPLETION_H
#include <lineedit.h>
static const char*const aurora_commands[]={
 "help","echo","ls","dir","exists","where","pwd","cd","cat","more","hexdump","touch","mkdir",
 "write","rm","rmdir","exec","run","fg","jobs","ps","kill","wait","stat","file","cp",
 "mv","uptime","sysinfo","sleep","history","clear","exit","wc","head","tail","cmp","crc32","free","mouse","desktop"
};
#define AURORA_COMMAND_COUNT (sizeof(aurora_commands)/sizeof(aurora_commands[0]))
/* Complete only the first token, at its end. Preserve existing arguments. */
static inline int line_complete(aurora_editor_t*e){
 uint32_t prefix=e->cursor,common=0,matches=0;const char*first=0;
 if(!prefix||prefix>e->length||(prefix<e->length&&e->text[prefix]!=' '))return 0;
 for(uint32_t i=0;i<prefix;i++)if(e->text[i]==' ')return 0;
 for(uint32_t n=0;n<AURORA_COMMAND_COUNT;n++){
  const char*word=aurora_commands[n];uint32_t i=0;
  while(i<prefix&&word[i]&&word[i]==e->text[i])i++;
  if(i!=prefix)continue;
  if(!matches){first=word;while(word[common])common++;}
  else{uint32_t j=0;while(j<common&&word[j]&&word[j]==first[j])j++;common=j;}
  matches++;
 }
 if(!matches)return 0;
 uint32_t extra=common-prefix;
 if(extra>127u-e->length)return 0;
 for(uint32_t i=prefix;i<common;i++)line_insert(e,first[i]);
 return extra;
}
#endif
