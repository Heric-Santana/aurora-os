#include <aurora.h>
#include <hexline.h>
#include <pager.h>
#include <history.h>
#include <lineedit.h>
#include <completion.h>
#include <filecounts.h>
#include <headlines.h>
#include <taillines.h>
#include <filecompare.h>
#include <filechecksum.h>
#include <waitargs.h>
#include <execargs.h>
#include <pointer.h>
#include <desktop.h>
static aurora_editor_t editor;
static int running=1;
static int desktop_file_status;
static uint32_t background_pid;
static aurora_history_t history;
static int starts(const char*a,const char*b){while(*b&&*a==*b){a++;b++;}return *b==0;}
static int same(const char*a,const char*b){while(*a&&*b&&*a==*b){a++;b++;}return *a==0&&*b==0;}
static void welcome(void){
 aurora_console_color(10);aurora_puts("\n  A U R O R A\n");
 aurora_console_color(7);aurora_puts("  Aurora OS 0.6-dev  |  Terminal\n\n");
 aurora_console_color(15);aurora_puts("  Type help to explore. Tab completes commands.\n");
 aurora_console_color(7);aurora_puts("  Arrow keys edit your line. Ctrl+C stops a foreground program.\n\n");
 aurora_console_color(15);
}
static void prompt(void){aurora_console_color(10);aurora_puts("aurora");aurora_console_color(15);aurora_puts("$ ");}
static void print_number(uint32_t value){char b[11];uint32_t n=0;do{b[n++]=(char)('0'+value%10u);value/=10u;}while(value);while(n){char ch[2]={b[--n],0};aurora_puts(ch);}}
static int parse_pid(const char*p,uint32_t*out){uint32_t value=0;while(*p==' ')p++;if(*p<'0'||*p>'9')return 0;while(*p>='0'&&*p<='9'){uint32_t digit=(uint32_t)(*p++-'0');if(value>(0xFFFFFFFFu-digit)/10u)return 0;value=value*10u+digit;}while(*p==' ')p++;if(*p||!value)return 0;*out=value;return 1;}
static void mouse_monitor(void){
 if(aurora_mouse_available()!=1){aurora_puts("PS/2 mouse unavailable\n");return;}
 if(aurora_mouse_read(0)!=-1||aurora_mouse_read((aurora_mouse_event_t*)0x50000000u)!=-1){aurora_puts("mouse: input validation failed\n");return;}
 aurora_puts("Move the mouse or press a button. Ctrl+C returns to the shell.\n");
 aurora_pointer_t pointer={360,200};
 if(aurora_console_pointer(40,12,1)<0){aurora_puts("mouse: pointer unavailable\n");return;}
 for(;;){
  char ch;int input=aurora_console_read(&ch);if(input<0||(input>0&&ch==AURORA_CTRL_C))break;
  aurora_mouse_event_t event;int result=aurora_mouse_read(&event);
  if(result<0){aurora_puts("mouse: read failed\n");break;}
  if(result){
   aurora_puts("dx=");if(event.dx<0)aurora_puts("-");print_number(event.dx<0?0u-(uint32_t)event.dx:(uint32_t)event.dx);
   aurora_puts(" dy=");if(event.dy<0)aurora_puts("-");print_number(event.dy<0?0u-(uint32_t)event.dy:(uint32_t)event.dy);
   aurora_puts(" buttons=");print_number(event.buttons);aurora_puts("\n");
   pointer_move(&pointer,event.dx,event.dy);
   if(aurora_console_pointer((uint32_t)pointer.x/9u,(uint32_t)pointer.y/16u,1)<0)break;
  }
  if(aurora_yield()<0)break;
 }
 aurora_console_pointer(0,0,0);
}
static void desktop_number(uint32_t row,const char*label,uint32_t value){
 char number[11],line[58];uint32_t used=0,n=0;
 while(label[used]&&used<45u){line[used]=label[used];used++;}
 do{number[n++]=(char)('0'+value%10u);value/=10u;}while(value);
 while(n)line[used++]=number[--n];
 line[used]=0;aurora_console_draw(23,row,15,line);
}
static char desktop_path[96]="/docs";
static int desktop_scroll=0;
static void desktop_panel(int selected,int root_view,int file_row){
 char blank[81];for(uint32_t i=0;i<80;i++)blank[i]=' ';blank[80]=0;
 for(uint32_t row=0;row<25;row++)aurora_console_draw(0,row,row==0||row==24?0x2F:15,blank);
 aurora_console_draw(2,0,0x2F,"AURORA OS   /   Workspace");
 aurora_console_draw(2,3,10,"Applications");
 aurora_console_draw(2,5,0x2F,"   Terminal     ");
 aurora_console_draw(2,8,selected==DESKTOP_FILES?0x2F:15,"   Files        ");
 aurora_console_draw(2,11,selected==DESKTOP_SYSTEM?0x2F:15,"   System       ");
 aurora_console_draw(2,24,0x2F,"1 Terminal   2 Files   3 System   |   Ctrl+C returns to shell");
 if(selected==DESKTOP_FILES){
  const char*path=desktop_path;aurora_console_draw(23,3,10,"Files");aurora_console_draw(30,3,10,path);aurora_console_draw(23,4,7,"0 Root 4 Toggle 9 Docs b Back");aurora_console_draw(23,5,7,"n New dir  f New file  r Rename  e Edit  j/k Select");char listing[1024];int n=aurora_readdir(path,listing,sizeof(listing)-1u);
  if(n<0){aurora_console_draw(23,6,15,"Directory unavailable");return;}
  listing[n]=0;uint32_t row=6,pos=0;int skipped=0;
  while(pos<(uint32_t)n&&skipped<desktop_scroll){while(pos<(uint32_t)n&&listing[pos]!='\n')pos++;if(pos<(uint32_t)n)pos++;skipped++;}
  while(pos<(uint32_t)n&&row<17u){char line[57];uint32_t used=0;
   while(pos<(uint32_t)n&&listing[pos]!='\n'){char ch=listing[pos++];if(used<56u)line[used++]=ch>=32&&ch<=126?ch:' ';}
   if(pos<(uint32_t)n)pos++;
   line[used]=0;aurora_console_draw(23,row,(row==6u+(uint32_t)file_row)?0x2F:15,line);row++;
  }
  if(desktop_file_status==1)aurora_console_draw(23,20,10,"Operation completed successfully.");
  else if(desktop_file_status==-1)aurora_console_draw(23,20,12,"Operation failed. Check name and path.");
 }else if(selected==DESKTOP_SYSTEM){
  aurora_console_draw(23,3,10,"System");aurora_memory_info_t memory;aurora_clock_t clock;aurora_process_t processes[8];
  if(aurora_memory_info(&memory)==0){desktop_number(6,"Managed memory (KiB): ",memory.managed_kib);desktop_number(8,"Free memory (KiB): ",memory.free_kib);}
  int count=aurora_process_list(processes,8);if(count>=0)desktop_number(10,"Processes: ",(uint32_t)count);
  if(aurora_clock(&clock)==0&&clock.frequency)desktop_number(12,"Uptime (seconds): ",clock.ticks/clock.frequency);
 }else{
  aurora_console_draw(23,3,10,"Welcome to Aurora");
  aurora_console_draw(23,6,15,"Select an application with the mouse.");
  aurora_console_draw(23,8,7,"Keyboard shortcuts: 1, 2, 3.");
  aurora_console_draw(23,10,7,"This workspace uses the current text display.");
 }
}
static int desktop_file_rows(void){
 char listing[1024];int n=aurora_readdir(desktop_path,listing,sizeof(listing)-1u);
 if(n<=0)return 0;
 int count=0;for(int i=0;i<n;i++)if(listing[i]=='\n')count++;
 if(listing[n-1]!='\n')count++;
 return count;
}
/* Stream text from FAT in bounded blocks; never allocate the entire file. */
static void desktop_text_view(const char*path){
 aurora_file_info_t info;
 if(aurora_stat(path,&info)<0||info.type==2)return;
 uint32_t limit=info.size>65536u?65536u:info.size;
 int fd=aurora_open(path);
 if(fd<0)return;
 char block[256];
 uint32_t done=0,lines=0,max_columns=0,current_width=0;
 int binary=0,last_newline=1;
 while(done<limit){
  uint32_t want=limit-done;if(want>sizeof(block))want=sizeof(block);
  int got=aurora_read(fd,block,want);
  if(got<=0)break;
  for(int i=0;i<got;i++){
   unsigned char ch=(unsigned char)block[i];
   if(ch==0||(ch<32&&ch!='\n'&&ch!='\r'&&ch!='\t'))binary=1;
   if(ch=='\n'){lines++;if(current_width>max_columns)max_columns=current_width;current_width=0;}
   else if(ch!='\r')current_width++;
   last_newline=(ch=='\n');
  }
  done+=(uint32_t)got;
 }
 if(current_width>max_columns)max_columns=current_width;
 if(!last_newline&&done)lines++;
 if(binary||!done){
  aurora_close(fd);
  char blank[81];for(int j=0;j<80;j++)blank[j]=' ';blank[80]=0;
  for(int row=0;row<25;row++)aurora_console_draw(0,row,row==0||row==24?0x2F:15,blank);
  aurora_console_draw(2,0,0x2F,"AURORA OS / File information");
  aurora_console_draw(2,4,15,path);
  char size_text[32],size_digits[11];uint32_t size_value=info.size,size_n=0,size_i=0;
  const char*size_label="Size: ";while(*size_label)size_text[size_i++]=*size_label++;
  do{size_digits[size_n++]=(char)('0'+size_value%10u);size_value/=10u;}while(size_value&&size_n<sizeof(size_digits));
  while(size_n)size_text[size_i++]=size_digits[--size_n];
  size_label=" bytes";while(*size_label&&size_i<sizeof(size_text)-1u)size_text[size_i++]=*size_label++;
  size_text[size_i]=0;aurora_console_draw(2,6,7,size_text);
  if(binary)aurora_console_draw(2,8,12,"Binary file detected; text preview unavailable.");
  else if(info.size==0)aurora_console_draw(2,8,7,"Empty file (0 bytes).");
  else aurora_console_draw(2,8,12,"Could not read file data.");
  aurora_console_draw(2,24,0x2F,"Press q or Enter to return");
  for(;;){
   char key;int input=aurora_console_read(&key);
   if(input<0||(input>0&&(key=='q'||key=='\\n'||key=='\\r'||key==AURORA_CTRL_C)))break;
   if(aurora_yield()<0)break;
  }
  return;
 }
 int offset=0,horizontal=0,max_offset=lines>20u?(int)(lines-20u):0;
 int max_horizontal=max_columns>76u?(int)(max_columns-76u):0;
 for(;;){
  char blank[81];for(int j=0;j<80;j++)blank[j]=' ';blank[80]=0;
  for(int row=0;row<25;row++)aurora_console_draw(0,row,row==0||row==24?0x2F:15,blank);
  aurora_console_draw(2,0,0x2F,"AURORA OS / Text viewer (read only)");
  char meta[64],digits[11];uint32_t value=info.size,dn=0,mi=0;
  const char*label="Size: ";while(*label)meta[mi++]=*label++;
  do{digits[dn++]=(char)('0'+value%10u);value/=10u;}while(value&&dn<sizeof(digits));
  while(dn)meta[mi++]=digits[--dn];
  label=" bytes | Lines: ";while(*label&&mi<sizeof(meta)-1u)meta[mi++]=*label++;
  value=lines;dn=0;
  do{digits[dn++]=(char)('0'+value%10u);value/=10u;}while(value&&dn<sizeof(digits));
  while(dn&&mi<sizeof(meta)-1u)meta[mi++]=digits[--dn];
  meta[mi]=0;aurora_console_draw(2,1,7,meta);
  aurora_console_draw(2,2,7,"h/l horizontal  H/L ends  j/k line  J/K page  g/G ends");
  aurora_console_draw(2,24,0x2F,info.size>done?"q back  PARTIAL (64 KiB)":"q back");
  if(aurora_seek(fd,0)<0)break;
  uint32_t pos=0,line=0;
  int col=0,line_col=0,readpos=0,readlen=0;
  char text[77];
  while(pos<done&&line<(uint32_t)(offset+20)){
   if(readpos>=readlen){
    uint32_t want=done-pos;if(want>sizeof(block))want=sizeof(block);
    readlen=aurora_read(fd,block,want);readpos=0;
    if(readlen<=0)break;
   }
   char ch=block[readpos++];pos++;
   if(ch=='\n'){
    text[col]=0;
    if(line>=(uint32_t)offset)aurora_console_draw(2,line-(uint32_t)offset+3u,15,text);
    col=0;line_col=0;line++;
   }else if(ch!='\r'){
    if(line_col>=horizontal&&line_col<horizontal+76&&col<76)text[col++]=ch=='\t'?' ':ch;
    line_col++;
   }
  }
  if(col&&line<(uint32_t)(offset+20)&&line>=(uint32_t)offset){
   text[col]=0;aurora_console_draw(2,line-(uint32_t)offset+3u,15,text);
  }
  char key;int input=aurora_console_read(&key);
  if(input<0)break;
  if(input>0){
   if(key=='q'||key=='\n'||key=='\r'||key==AURORA_CTRL_C)break;
   if(key=='j'&&offset<max_offset)offset++;
   if(key=='k'&&offset>0)offset--;
   if(key=='J')offset=offset+10<max_offset?offset+10:max_offset;
   if(key=='K')offset=offset>10?offset-10:0;
   if(key=='g')offset=0;
   if(key=='G')offset=max_offset;
   if(key=='h'&&horizontal>0)horizontal--;
   if(key=='l'&&horizontal<max_horizontal)horizontal++;
   if(key=='H')horizontal=0;
   if(key=='L')horizontal=max_horizontal;
  }
  if(aurora_yield()<0)break;
 }
 aurora_close(fd);
}
static int desktop_inspect(int root_view,int file_row){
 (void)root_view;
 char listing[1024];
 int n=aurora_readdir(desktop_path,listing,sizeof(listing)-1u);
 if(n<=0)return 0;
 uint32_t pos=0;int row=0;
 while(pos<(uint32_t)n&&row<file_row+desktop_scroll){
  while(pos<(uint32_t)n&&listing[pos]!='\n')pos++;
  if(pos<(uint32_t)n)pos++;
  row++;
 }
 if(pos>=(uint32_t)n)return 0;
 char name[64];uint32_t used=0;
 while(pos<(uint32_t)n&&listing[pos]!='\n'){
  if(used<sizeof(name)-1u)name[used++]=listing[pos];
  pos++;
 }
 name[used]=0;if(!used)return 0;
 char path[96];uint32_t i=0;
 const char*prefix=desktop_path;
 while(*prefix&&i<sizeof(path)-2u)path[i++]=*prefix++;
 if(i>1u)path[i++]='/';
 if(i+used>=sizeof(path)){
  aurora_console_draw(23,23,12,"Path too long");return 0;
 }
 for(uint32_t j=0;j<used;j++)path[i++]=name[j];
 path[i]=0;
 aurora_file_info_t info;
 if(aurora_stat(path,&info)<0)return 0;
 if(info.type==2){
  uint32_t j=0;
  while(path[j]&&j<sizeof(desktop_path)-1u){desktop_path[j]=path[j];j++;}
  desktop_path[j]=0;
  return 1;
 }
 desktop_text_view(path);
 return 2;
}
static int desktop_valid_fat83(const char*name){
 uint32_t base=0,ext=0;int dotted=0;
 if(!name||!*name)return 0;
 for(uint32_t i=0;name[i];i++){
  char ch=name[i];
  if(ch=='.'){
   if(dotted||!base)return 0;
   dotted=1;continue;
  }
  int valid=(ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_'||ch=='-';
  if(!valid)return 0;
  if(dotted){if(++ext>3u)return 0;}
  else if(++base>8u)return 0;
 }
 return base>0u&&(!dotted||ext>0u);
}
static int desktop_rename_selected(int file_row){
 char listing[1024];int n=aurora_readdir(desktop_path,listing,sizeof(listing)-1u);
 if(n<=0)return -1;
 uint32_t pos=0;int row=0;
 while(pos<(uint32_t)n&&row<file_row+desktop_scroll){while(pos<(uint32_t)n&&listing[pos]!='\n')pos++;if(pos<(uint32_t)n)pos++;row++;}
 if(pos>=(uint32_t)n)return -1;
 char name[64];uint32_t used=0;
 while(pos<(uint32_t)n&&listing[pos]!='\n'){if(used<sizeof(name)-1u)name[used++]=listing[pos];pos++;}
 name[used]=0;if(!used)return -1;
 char source[96],destination[96];uint32_t i=0;
 while(desktop_path[i]&&i<sizeof(source)-2u){source[i]=desktop_path[i];i++;}
 if(i>1u)source[i++]='/';
 if(i+used>=sizeof(source))return -1;
 for(uint32_t j=0;j<used;j++)source[i++]=name[j];source[i]=0;
 aurora_file_info_t info;if(aurora_stat(source,&info)<0||info.type==2)return -1;
 char blank[81];for(int j=0;j<80;j++)blank[j]=' ';blank[80]=0;
 for(int r=0;r<25;r++)aurora_console_draw(0,r,r==0||r==24?0x2F:15,blank);
 aurora_console_draw(2,0,0x2F,"AURORA OS / Rename file");
 aurora_console_draw(2,4,15,"Current name:");aurora_console_draw(2,5,7,name);
 aurora_console_draw(2,8,15,"New FAT 8.3 name (max 12 chars):");
 aurora_console_draw(2,24,0x2F,"Enter rename  |  Esc cancel");
 char next[13];uint32_t len=0;next[0]=0;
 for(;;){
  for(int j=0;j<12;j++)blank[j]=' ';blank[12]=0;
  for(uint32_t j=0;j<len;j++)blank[j]=next[j];
  aurora_console_draw(2,10,15,blank);
  char key;int input=aurora_console_read(&key);
  if(input<0)return -1;
  if(input>0){
   if(key==27)return 0;
   if(key=='\n'||key=='\r')break;
   if(key==AURORA_CTRL_C)return 0;
   if(key=='\b'||key==127){if(len)next[--len]=0;continue;}
   if(key>='!'&&key<='~'&&key!='/'&&key!='\\'&&len<12u){next[len++]=key;next[len]=0;}
  }
  if(aurora_yield()<0)return -1;
 }
 if(!len)return 0;
 i=0;while(desktop_path[i]&&i<sizeof(destination)-2u){destination[i]=desktop_path[i];i++;}
 if(i>1u)destination[i++]='/';
 if(i+len>=sizeof(destination))return -1;
 for(uint32_t j=0;j<len;j++)destination[i++]=next[j];destination[i]=0;
 return aurora_rename(source,destination)<0?-1:1;
}
static int desktop_create_directory(void){
 char blank[81];for(int j=0;j<80;j++)blank[j]=' ';blank[80]=0;
 for(int r=0;r<25;r++)aurora_console_draw(0,r,r==0||r==24?0x2F:15,blank);
 aurora_console_draw(2,0,0x2F,"AURORA OS / New directory");
 aurora_console_draw(2,4,15,"Directory name (FAT 8.3, max 12 chars):");
 aurora_console_draw(2,24,0x2F,"Enter create  |  Esc cancel");
 char name[13];uint32_t len=0;name[0]=0;
 for(;;){
  for(int j=0;j<12;j++)blank[j]=' ';blank[12]=0;
  for(uint32_t j=0;j<len;j++)blank[j]=name[j];
  aurora_console_draw(2,7,15,blank);
  char key;int input=aurora_console_read(&key);
  if(input<0)return -1;
  if(input>0){
   if(key==27||key==AURORA_CTRL_C)return 0;
   if(key=='\\n'||key=='\\r')break;
   if(key=='\\b'||key==127){if(len)name[--len]=0;continue;}
   if(key>='!'&&key<='~'&&key!='/'&&key!='\\\\'&&len<12u){name[len++]=key;name[len]=0;}
  }
  if(aurora_yield()<0)return -1;
 }
 if(!len)return 0;
 if(!desktop_valid_fat83(name))return -1;
 char destination[96];uint32_t i=0;
 while(desktop_path[i]&&i<sizeof(destination)-2u){destination[i]=desktop_path[i];i++;}
 if(i>1u)destination[i++]='/';
 if(i+len>=sizeof(destination))return -1;
 for(uint32_t j=0;j<len;j++)destination[i++]=name[j];destination[i]=0;
 return aurora_mkdir(destination)<0?-1:1;
}
static uint32_t desktop_editor_vertical(const char *text,uint32_t length,uint32_t cursor,int down){
 uint32_t start=cursor;
 while(start&&text[start-1u]!='\n')start--;
 uint32_t column=cursor-start,end=start;
 while(end<length&&text[end]!='\n')end++;
 if(down){
  if(end>=length)return cursor;
  uint32_t next=end+1u,next_end=next;
  while(next_end<length&&text[next_end]!='\n')next_end++;
  uint32_t target=next+column;
  return target>next_end?next_end:target;
 }
 if(!start)return cursor;
 uint32_t previous_end=start-1u,previous_start=previous_end;
 while(previous_start&&text[previous_start-1u]!='\n')previous_start--;
 uint32_t target=previous_start+column;
 return target>previous_end?previous_end:target;
}
/* Small bounded text editor: append/backspace, newlines, Ctrl+S saves. */
static int desktop_edit_selected(int file_row){
 char listing[1024];int n=aurora_readdir(desktop_path,listing,sizeof(listing)-1u);
 if(n<=0)return -1;
 uint32_t pos=0;int row=0;
 while(pos<(uint32_t)n&&row<file_row+desktop_scroll){while(pos<(uint32_t)n&&listing[pos]!='\n')pos++;if(pos<(uint32_t)n)pos++;row++;}
 if(pos>=(uint32_t)n)return -1;
 char name[64];uint32_t used=0;
 while(pos<(uint32_t)n&&listing[pos]!='\n'){if(used<sizeof(name)-1u)name[used++]=listing[pos];pos++;}
 name[used]=0;if(!used)return -1;
 char path[96];uint32_t i=0;
 while(desktop_path[i]&&i<sizeof(path)-2u){path[i]=desktop_path[i];i++;}
 if(i>1u)path[i++]='/';
 if(i+used>=sizeof(path))return -1;
 for(uint32_t j=0;j<used;j++)path[i++]=name[j];path[i]=0;
 aurora_file_info_t info;if(aurora_stat(path,&info)<0||info.type==2||info.size>512u)return -1;
 char content[513];uint32_t length=0,cursor=0;
 if(info.size){
  int fd=aurora_open(path);if(fd<0)return -1;
  while(length<info.size){
   int got=aurora_read(fd,content+length,info.size-length);
   if(got<=0){aurora_close(fd);return -1;}
   for(int j=0;j<got;j++){unsigned char ch=(unsigned char)content[length+(uint32_t)j];if(ch==0||(ch<32&&ch!='\n'&&ch!='\r'&&ch!='\t')){aurora_close(fd);return -1;}}
   length+=(uint32_t)got;
  }
  if(aurora_close(fd)<0)return -1;
 }
 content[length]=0;
 char blank[81];for(int j=0;j<80;j++)blank[j]=' ';blank[80]=0;
 for(;;){
  for(int r=0;r<25;r++)aurora_console_draw(0,r,r==0||r==24?0x2F:15,blank);
  aurora_console_draw(2,0,0x2F,"AURORA OS / Text editor (512-byte limit)");
  aurora_console_draw(2,2,7,path);
  aurora_console_draw(2,3,7,"Arrows move; Home/End line; Del/Backspace edit.");
  aurora_console_draw(2,4,7,"Ctrl+S saves, Esc cancels.");
  uint32_t at=0;int line=0;char display[77];uint32_t col=0;
  while(at<length&&line<18){
   unsigned char ch=(unsigned char)content[at++];
   if(ch=='\n'){display[col]=0;aurora_console_draw(2,(uint32_t)(5+line),15,display);line++;col=0;}
   else if(ch!='\r'&&col<76u)display[col++]=(char)ch;
   else if(ch!='\r'&&col==76u){display[col]=0;aurora_console_draw(2,(uint32_t)(5+line),15,display);line++;col=0;display[col++]=(char)ch;}
  }
  if(line<18){display[col]=0;aurora_console_draw(2,(uint32_t)(5+line),15,display);}
  uint32_t cursor_line=0,cursor_col=0;
  for(uint32_t k=0;k<cursor;k++){
   if(content[k]=='\n'){cursor_line++;cursor_col=0;}
   else if(content[k]!='\r'){cursor_col++;if(cursor_col>=76u){cursor_line++;cursor_col=0;}}
  }
  if(cursor_line<18){char marker[2]={'_',0};aurora_console_draw(2+cursor_col,5+cursor_line,0x70,marker);}
  char meta[48];const char*label="Bytes: ";uint32_t m=0;while(*label)meta[m++]=*label++;
  uint32_t v=length;char digits[10];uint32_t dn=0;do{digits[dn++]=(char)('0'+v%10u);v/=10u;}while(v&&dn<sizeof(digits));
  while(dn)meta[m++]=digits[--dn];meta[m]=0;aurora_console_draw(2,23,7,meta);
  char key;int input=aurora_console_read(&key);
  if(input<0)return -1;
  if(input>0){
   if(key==27||key==AURORA_CTRL_C)return 0;
   if(key==19){return aurora_write_file(path,content,length)<0?-1:1;}
   if(key==AURORA_KEY_LEFT){if(cursor)cursor--;continue;}
   if(key==AURORA_KEY_RIGHT){if(cursor<length)cursor++;continue;}
   if(key==AURORA_KEY_UP){cursor=desktop_editor_vertical(content,length,cursor,0);continue;}
   if(key==AURORA_KEY_DOWN){cursor=desktop_editor_vertical(content,length,cursor,1);continue;}
   if(key==AURORA_KEY_HOME){while(cursor&&content[cursor-1]!='\n')cursor--;continue;}
   if(key==AURORA_KEY_END){while(cursor<length&&content[cursor]!='\n')cursor++;continue;}
   if(key==AURORA_KEY_DELETE){if(cursor<length){for(uint32_t k=cursor;k<length;k++)content[k]=content[k+1];length--;}continue;}
   if(key=='\b'||key==127){if(cursor){for(uint32_t k=cursor-1;k<length;k++)content[k]=content[k+1];cursor--;length--;}continue;}
   if(key=='\n'||key=='\r')key='\n';
   if((key=='\n'||(key>=32&&key<=126))&&length<512u){
    for(uint32_t k=length+1u;k>cursor;k--)content[k]=content[k-1u];
    content[cursor++]=key;length++;content[length]=0;
   }
  }
  if(aurora_yield()<0)return -1;
 }
}
static int desktop_create_file(void){
 char blank[81];for(int j=0;j<80;j++)blank[j]=' ';blank[80]=0;
 for(int r=0;r<25;r++)aurora_console_draw(0,r,r==0||r==24?0x2F:15,blank);
 aurora_console_draw(2,0,0x2F,"AURORA OS / New file");
 aurora_console_draw(2,4,15,"File name (FAT 8.3, max 12 chars):");
 aurora_console_draw(2,24,0x2F,"Enter create  |  Esc cancel");
 char name[13];uint32_t len=0;name[0]=0;
 for(;;){
  for(int j=0;j<12;j++)blank[j]=' ';blank[12]=0;
  for(uint32_t j=0;j<len;j++)blank[j]=name[j];
  aurora_console_draw(2,7,15,blank);
  char key;int input=aurora_console_read(&key);
  if(input<0)return -1;
  if(input>0){
   if(key==27||key==AURORA_CTRL_C)return 0;
   if(key=='\\n'||key=='\\r')break;
   if(key=='\\b'||key==127){if(len)name[--len]=0;continue;}
   if(key>='!'&&key<='~'&&key!='/'&&key!='\\\\'&&len<12u){name[len++]=key;name[len]=0;}
  }
  if(aurora_yield()<0)return -1;
 }
 if(!len)return 0;
 if(!desktop_valid_fat83(name))return -1;
 char destination[96];uint32_t i=0;
 while(desktop_path[i]&&i<sizeof(destination)-2u){destination[i]=desktop_path[i];i++;}
 if(i>1u)destination[i++]='/';
 if(i+len>=sizeof(destination))return -1;
 for(uint32_t j=0;j<len;j++)destination[i++]=name[j];destination[i]=0;
 return aurora_touch(destination)<0?-1:1;
}
static void desktop(void){
 int mouse=aurora_mouse_available()==1;uint32_t buttons=0;aurora_pointer_t pointer={360,200};int selected=0,root_view=0,file_row=0;
 aurora_console_clear();desktop_panel(0,root_view,file_row);aurora_console_move(1998);
 if(mouse)aurora_console_pointer(40,12,1);
 for(;;){
  int action=0;char ch;int input=aurora_console_read(&ch);
  if(input<0||(input>0&&ch==AURORA_CTRL_C))break;
  if(input>0&&ch>='1'&&ch<='3')action=ch-'0';
  if(input>0&&ch=='4'&&selected==DESKTOP_FILES){root_view=!root_view;{const char*p=root_view?"/":"/docs";uint32_t i=0;while(p[i]){desktop_path[i]=p[i];i++;}desktop_path[i]=0;}desktop_file_status=0;file_row=0;desktop_scroll=0;action=DESKTOP_FILES;}
  if(input>0&&ch=='0'&&selected==DESKTOP_FILES){root_view=1;desktop_path[0]='/';desktop_path[1]=0;desktop_file_status=0;file_row=0;desktop_scroll=0;action=DESKTOP_FILES;}
  if(input>0&&ch=='9'&&selected==DESKTOP_FILES){root_view=0;{const char*p="/docs";uint32_t i=0;while(p[i]){desktop_path[i]=p[i];i++;}desktop_path[i]=0;}desktop_file_status=0;file_row=0;desktop_scroll=0;action=DESKTOP_FILES;}
  if(input>0&&ch=='b'&&selected==DESKTOP_FILES){
   uint32_t n=0;while(desktop_path[n])n++;
   if(n>1u){while(n>1u&&desktop_path[n-1u]!='/')n--;desktop_path[n>1u?n-1u:1u]=0;}
   desktop_file_status=0;file_row=0;action=DESKTOP_FILES;
  }
  if(input>0&&ch=='j'&&selected==DESKTOP_FILES&&file_row+desktop_scroll+1<desktop_file_rows()){if(file_row<10)file_row++;else desktop_scroll++;action=DESKTOP_FILES;}
  if(input>0&&ch=='k'&&selected==DESKTOP_FILES){if(file_row>0)file_row--;else if(desktop_scroll>0)desktop_scroll--;action=DESKTOP_FILES;}
  if(input>0&&ch=='g'&&selected==DESKTOP_FILES){file_row=0;desktop_scroll=0;action=DESKTOP_FILES;}
  if(input>0&&ch=='G'&&selected==DESKTOP_FILES){int rows=desktop_file_rows();desktop_scroll=rows>11?rows-11:0;file_row=rows>0?(rows>11?10:rows-1):0;action=DESKTOP_FILES;}
  if(input>0&&ch=='r'&&selected==DESKTOP_FILES){int result=desktop_rename_selected(file_row);desktop_file_status=result<0?-1:result>0?1:0;if(result>0){file_row=0;desktop_scroll=0;}action=DESKTOP_FILES;}
  if(input>0&&ch=='e'&&selected==DESKTOP_FILES){int result=desktop_edit_selected(file_row);desktop_file_status=result<0?-1:result>0?1:0;action=DESKTOP_FILES;}
  if(input>0&&ch=='n'&&selected==DESKTOP_FILES){int result=desktop_create_directory();desktop_file_status=result<0?-1:result>0?1:0;if(result>0){file_row=0;desktop_scroll=0;}action=DESKTOP_FILES;}
  if(input>0&&ch=='f'&&selected==DESKTOP_FILES){int result=desktop_create_file();desktop_file_status=result<0?-1:result>0?1:0;if(result>0){file_row=0;desktop_scroll=0;}action=DESKTOP_FILES;}
  if(input>0&&(ch=='\n'||ch=='\r')&&selected==DESKTOP_FILES){{int result=desktop_inspect(root_view,file_row);if(result){if(result==1){desktop_file_status=0;file_row=0;desktop_scroll=0;}desktop_panel(DESKTOP_FILES,root_view,file_row);}}}
  if(mouse){aurora_mouse_event_t event;int result=aurora_mouse_read(&event);if(result<0)break;
   if(result){pointer_move(&pointer,event.dx,event.dy);uint32_t column=(uint32_t)pointer.x/9u,row=(uint32_t)pointer.y/16u;
    int clicked=desktop_click(buttons,event.buttons,column,row);
    if(selected==DESKTOP_FILES&&!(buttons&1u)&&(event.buttons&1u)&&column>=23u&&column<79u&&row>=6u&&row<17u){
     int candidate=(int)(row-6u);
     if(candidate+desktop_scroll<desktop_file_rows()){file_row=candidate;action=DESKTOP_FILES;}
    }
    buttons=event.buttons;if(clicked)action=clicked;
    aurora_console_pointer(column,row,1);
   }
  }
  if(action==DESKTOP_TERMINAL)break;
  if(action){selected=action;desktop_panel(action,root_view,file_row);}
  if(aurora_yield()<0)break;
 }
 aurora_console_pointer(0,0,0);aurora_console_clear();welcome();
}
static void child_jobs(int collect){
 aurora_process_t processes[8];int own=aurora_getpid(),count=aurora_process_list(processes,8);
 if(own<0||count<0){aurora_puts("jobs: process snapshot failed\n");return;}
 uint32_t found=0,pending=0;
 if(!collect)aurora_puts("PID STATE\n");
 for(int i=0;i<count;i++)if(processes[i].parent==(uint32_t)own){
  found++;uint32_t pid=processes[i].pid;
  if(collect){
   int status=0,result=aurora_wait((int)pid,&status);
   if(result==0){pending++;continue;}
   if(result<0){aurora_puts("wait: child unavailable\n");continue;}
   if(background_pid==pid)background_pid=0;
   aurora_puts("Completed PID ");print_number(pid);aurora_puts("; exit status: ");print_number((uint32_t)status);aurora_puts("\n");
  }else{
   print_number(pid);aurora_puts(" ");
   aurora_puts(processes[i].state==4?"completed":processes[i].state==3?"blocked":"running");aurora_puts("\n");
  }
 }
 if(!found)aurora_puts("No child jobs\n");
 else if(collect){aurora_puts("Running children: ");print_number(pending);aurora_puts("\n");}
}
static int foreground_wait(int pid,int*status,uint32_t milliseconds){
 aurora_clock_t start,now;uint32_t duration=0;
 if(milliseconds){
  if(aurora_clock(&start)<0||!start.frequency||start.frequency>1000u)return -1;
  duration=(milliseconds*start.frequency+999u)/1000u+1u;
 }
 for(;;){
  int result=aurora_wait(pid,status);if(result!=0)return result;
  char ch;int input=aurora_console_read(&ch);if(input<0)return -1;
  int interrupted=input>0&&ch==AURORA_CTRL_C,expired=0;
  if(milliseconds){
   if(aurora_clock(&now)<0||now.frequency!=start.frequency)return -1;
   expired=(uint32_t)(now.ticks-start.ticks)>=duration;
  }
  if(interrupted||expired){
   int killed=aurora_kill((uint32_t)pid);result=aurora_wait_until_exit(pid,status);
   if(killed==0)aurora_puts(interrupted?"^C\nexec: child interrupted\n":"exec: timeout; child terminated\n");
   return result;
  }
  if(aurora_yield()<0)return -1;
 }
}
static void cat(const char*p){char b[256];int fd=aurora_open(p);if(fd<0){aurora_puts("cat: file not found\n");return;}for(;;){int n=aurora_read(fd,b,sizeof(b));if(n<0){aurora_puts("cat: read failed\n");break;}if(!n)break;if(aurora_console_write(b,(uint32_t)n)!=n){aurora_puts("cat: output failed\n");break;}}aurora_close(fd);aurora_puts("\n");}
static int more_key(void){
 aurora_puts("-- more: Space=page Enter=line Q=quit --");
 int result;
 for(;;){char ch;int n=aurora_console_read(&ch);if(n<0){result=-1;break;}if(!n){aurora_yield();continue;}
  if(ch=='q'||ch=='Q'){result=0;break;}if(ch==' '){result=22;break;}if(ch=='\n'){result=1;break;}
 }
 aurora_puts("\r                                       \r");return result;
}
static void more(const char*path){
 int fd=aurora_open(path);aurora_file_info_t info;
 if(fd<0){aurora_puts("more: cannot open file\n");return;}
 if(aurora_stat(path,&info)<0){aurora_close(fd);aurora_puts("more: stat failed\n");return;}
 uint8_t data[256];char out[128];uint32_t used=0,consumed=0;aurora_pager_t page={0,0,22};
 for(;;){
  int n=aurora_read(fd,data,sizeof(data));if(n<0){aurora_puts("more: read failed\n");break;}if(!n)break;
  for(int i=0;i<n;i++){
   consumed++;char ch=aurora_pager_text(data[i]);if(!ch)continue;
   out[used++]=ch;int pause=aurora_pager_feed(&page,ch)&&consumed<info.size;
   if(used==sizeof(out)||pause){if(aurora_console_write(out,used)!=(int)used)goto done;used=0;}
   if(pause){int rows=more_key();if(rows<=0)goto done;page.rows=0;page.limit=(uint32_t)rows;}
  }
 }
 if(used)aurora_console_write(out,used);
 done:aurora_close(fd);aurora_puts("\n");
}
static void hexdump(const char*path){
 uint8_t data[512];char out[78];uint32_t offset=0;int fd=aurora_open(path);
 if(fd<0){aurora_puts("hexdump: cannot open file\n");return;}
 for(;;){
  int n=aurora_read(fd,data,sizeof(data));
  if(n<0){aurora_puts("hexdump: read failed\n");break;}
  if(!n)break;
  for(uint32_t pos=0;pos<(uint32_t)n;pos+=16u){
   uint32_t count=(uint32_t)n-pos;if(count>16u)count=16u;
   uint32_t length=aurora_hexline(out,sizeof(out),offset+pos,data+pos,count);
   if(!length||aurora_console_write(out,length)!=(int)length){aurora_close(fd);aurora_puts("hexdump: output failed\n");return;}
  }
  offset+=(uint32_t)n;
 }
 aurora_close(fd);
}
static void wc(const char*path){
 int fd=aurora_open(path);uint8_t data[256];char out[34];aurora_filecounts_t counts={0};
 if(fd<0){aurora_puts("wc: cannot open file\n");return;}
 for(;;){int n=aurora_read(fd,data,sizeof(data));
  if(n<0){aurora_close(fd);aurora_puts("wc: read failed\n");return;}
  if(!n)break;
  filecounts_feed(&counts,data,(uint32_t)n);
 }
 aurora_close(fd);uint32_t length=filecounts_format(out,sizeof(out),&counts);
 aurora_puts("LINES WORDS BYTES\n");
 if(aurora_console_write(out,length)!=(int)length)aurora_puts("wc: output failed\n");
}
static void head(const char*path,uint32_t remaining){
 int fd=aurora_open(path);uint8_t data[256];int last='\n';
 if(fd<0){aurora_puts("head: cannot open file\n");return;}
 while(remaining){int n=aurora_read(fd,data,sizeof(data));
  if(n<0){aurora_puts("head: read failed\n");break;}
  if(!n)break;
  uint32_t used=headlines_take(&remaining,data,(uint32_t)n);
  uint32_t shown=0;for(uint32_t i=0;i<used;i++){char ch=aurora_pager_text(data[i]);if(ch)data[shown++]=(uint8_t)ch;}
  if(shown&&aurora_console_write(data,shown)!=(int)shown){aurora_puts("head: output failed\n");break;}
  if(shown)last=data[shown-1];
 }
 aurora_close(fd);if(last!='\n')aurora_puts("\n");
}
static void tail(const char*path,uint32_t wanted){
 int fd=aurora_open(path);uint8_t data[256];aurora_taillines_t state={0};int last='\n';
 if(fd<0){aurora_puts("tail: cannot open file\n");return;}
 for(;;){int n=aurora_read(fd,data,sizeof(data));if(n<0)goto read_error;if(!n)break;taillines_feed(&state,data,(uint32_t)n);}
 if(aurora_seek(fd,0)<0){aurora_puts("tail: seek failed\n");goto done;}
 uint32_t skip=taillines_skip(&state,wanted);
 for(;;){int n=aurora_read(fd,data,sizeof(data));if(n<0)goto read_error;if(!n)break;
  uint32_t start=taillines_start(&skip,data,(uint32_t)n),shown=0;
  for(uint32_t i=start;i<(uint32_t)n;i++){char ch=aurora_pager_text(data[i]);if(ch)data[shown++]=(uint8_t)ch;}
  if(shown&&aurora_console_write(data,shown)!=(int)shown){aurora_puts("tail: output failed\n");goto done;}
  if(shown)last=data[shown-1];
 }
 goto done;
 read_error:aurora_puts("tail: read failed\n");
 done:aurora_close(fd);if(last!='\n')aurora_puts("\n");
}
static int32_t compare_read(void*ctx,uint8_t*data,uint32_t count){return aurora_read(*(int*)ctx,data,count);}
static void cmp(const char*a,const char*b){
 int left=aurora_open(a);if(left<0){aurora_puts("cmp: cannot open first file\n");return;}
 int right=aurora_open(b);if(right<0){aurora_close(left);aurora_puts("cmp: cannot open second file\n");return;}
 uint32_t offset;int result=filecompare_stream(compare_read,&left,&right,&offset);
 aurora_close(left);aurora_close(right);
 if(result<0)aurora_puts("cmp: read failed\n");
 else if(!result)aurora_puts("files are identical\n");
 else{aurora_puts("files differ at byte offset ");print_number(offset);aurora_puts("\n");}
}
static void checksum(const char*path){
 int fd=aurora_open(path);if(fd<0){aurora_puts("crc32: cannot open file\n");return;}
 uint32_t crc;int result=filechecksum_stream(compare_read,&fd,&crc);aurora_close(fd);
 if(result<0){aurora_puts("crc32: read failed\n");return;}
 char out[10];uint32_t count=filechecksum_format(out,sizeof(out),crc);aurora_puts("CRC32: ");
 if(aurora_console_write(out,count)!=(int)count)aurora_puts("crc32: output failed\n");
}
static void run(char*cmd){
 if(same(cmd,"exit")){
  int collected=aurora_stop_children();
  if(collected<0){aurora_puts("exit: child cleanup failed; shell remains open\n");return;}
  if(collected){aurora_puts("Collected child jobs: ");print_number((uint32_t)collected);aurora_puts("\n");}
  background_pid=0;running=0;return;
 }
 if(same(cmd,"free")){
  aurora_memory_info_t memory;
  if(aurora_memory_info(&memory)<0||memory.free_kib>memory.managed_kib){aurora_puts("free: memory information unavailable\n");return;}
  aurora_puts("MANAGED USED FREE (KiB)\n");print_number(memory.managed_kib);aurora_puts(" ");
  print_number(memory.managed_kib-memory.free_kib);aurora_puts(" ");print_number(memory.free_kib);aurora_puts("\n");return;
 }
 if(same(cmd,"help")){for(uint32_t i=0;i<AURORA_COMMAND_COUNT;i++){aurora_puts(aurora_commands[i]);aurora_puts(i+1u==AURORA_COMMAND_COUNT?"\n":" ");}aurora_puts("Tab completes commands; arrows edit; Up/Down recall history.\nCtrl+C cancels input or interrupts a foreground child; Ctrl+A/E move to start/end; Ctrl+L redraws.\nexit stops and collects direct child jobs.\njobs lists child jobs; wait all collects completed children without blocking.\nfg [pid]: foreground the latest run child or a specific child.\nwait <pid> [milliseconds]: optional deadline, up to 60000 ms.\nexec -t <milliseconds> <program> [args]: terminate child on timeout.\n");return;}
 if(same(cmd,"clear")){if(aurora_console_clear()<0)aurora_puts("clear: console unavailable\n");else welcome();return;}
 if(same(cmd,"history")){for(uint32_t i=0;i<history.count;i++){print_number(i+1u);aurora_puts(" ");aurora_puts(history_at(&history,i));aurora_puts("\n");}return;}
 if(same(cmd,"sysinfo")){
  aurora_memory_info_t memory;aurora_clock_t clock;aurora_process_t processes[8];
  aurora_puts("Aurora OS 0.6-dev (i386)\n");
  if(aurora_memory_info(&memory)==0){
   aurora_puts("Memory total: ");print_number(memory.managed_kib);aurora_puts(" KiB\n");
   aurora_puts("Memory free:  ");print_number(memory.free_kib);aurora_puts(" KiB\n");
  }else aurora_puts("Memory: unavailable\n");
  int count=aurora_process_list(processes,8);
  if(count>=0){aurora_puts("Processes shown: ");print_number((uint32_t)count);aurora_puts(" (max 8 per query)\n");}
  else aurora_puts("Processes: unavailable\n");
  if(aurora_clock(&clock)==0&&clock.frequency){
   aurora_puts("Uptime: ");print_number(clock.ticks/clock.frequency);aurora_puts(" seconds\n");
  }else aurora_puts("Uptime: unavailable\n");
  return;
 }
 if(same(cmd,"uptime")){aurora_clock_t clock;if(aurora_clock(&clock)<0||!clock.frequency)aurora_puts("uptime failed\n");else{print_number(clock.ticks/clock.frequency);aurora_puts(" seconds\n");}return;}
 if(same(cmd,"sleep")||starts(cmd,"sleep ")){uint32_t ms;if(!parse_pid(cmd+5,&ms)||ms>60000u)aurora_puts("usage: sleep <milliseconds 1..60000>\n");else if(aurora_sleep_ms(ms)<0)aurora_puts("sleep failed\n");return;}
 if(same(cmd,"file")||starts(cmd,"file ")){
  const char*p=cmd+4;while(*p==' ')p++;
  if(!*p){aurora_puts("usage: file <path>\n");return;}
  aurora_file_info_t info;
  if(aurora_stat(p,&info)<0){aurora_puts("file: not found\n");return;}
  if(info.type==2){aurora_puts("directory\n");return;}
  if(info.type!=1){aurora_puts("unknown entry type\n");return;}
  aurora_puts("regular file, ");print_number(info.size);aurora_puts(" bytes");
  int fd=aurora_open(p);
  if(fd>=0){
   unsigned char header[4];int n=aurora_read(fd,header,sizeof(header));
   if(n==4&&header[0]==0x7f&&header[1]=='E'&&header[2]=='L'&&header[3]=='F')aurora_puts(", ELF executable");
   if(aurora_close(fd)<0)aurora_puts(" (close failed)");
  }
  aurora_puts("\n");return;
 }
 if(starts(cmd,"stat ")){const char*p=cmd+5;while(*p==' ')p++;aurora_file_info_t info;if(!*p||aurora_stat(p,&info)<0){aurora_puts("stat: unavailable\n");return;}aurora_puts(info.type==2?"directory":"file");aurora_puts(" size: ");print_number(info.size);aurora_puts(" bytes\n");return;}
 if(same(cmd,"cp")||starts(cmd,"cp ")||same(cmd,"cmp")||starts(cmd,"cmp ")){
  int compare=cmd[1]=='m';const char*usage=compare?"usage: cmp <first> <second>\n":"usage: cp <source> <destination>\n";
  char*p=cmd+(compare?3:2);while(*p==' ')p++;char*d=p;while(*d&&*d!=' ')d++;
  if(!*p||!*d){aurora_puts(usage);return;}*d++=0;while(*d==' ')d++;
  char*end=d;while(*end&&*end!=' ')end++;if(*end){*end++=0;while(*end==' ')end++;}
  if(!*d||*end){aurora_puts(usage);return;}
  if(compare)cmp(p,d);else if(aurora_copy(p,d)<0)aurora_puts("cp failed\n");else aurora_puts("file copied\n");return;
 }
 if(same(cmd,"mv")||starts(cmd,"mv ")){
  char*p=cmd+2;while(*p==' ')p++;char*d=p;while(*d&&*d!=' ')d++;
  if(!*p||!*d){aurora_puts("usage: mv <source> <destination>\n");return;}*d++=0;while(*d==' ')d++;
  char*end=d;while(*end&&*end!=' ')end++;if(*end){*end++=0;while(*end==' ')end++;}
  if(!*d||*end){aurora_puts("usage: mv <source> <destination>\n");return;}
  if(aurora_rename(p,d)<0)aurora_puts("mv failed (same directory, FAT 8.3 names only)\n");else aurora_puts("renamed\n");return;
 }
 if(same(cmd,"ps")){aurora_process_t p[8];int n=aurora_process_list(p,8);if(n<0){aurora_puts("ps failed\n");return;}aurora_puts("PID PARENT STATE\n");for(int i=0;i<n;i++){print_number(p[i].pid);aurora_puts(" ");print_number(p[i].parent);aurora_puts(" ");const char*state=p[i].state==1?"ready":p[i].state==2?"running":p[i].state==3?"blocked":p[i].state==4?"terminated":"unknown";aurora_puts(state);aurora_puts("\n");}return;}
 if(same(cmd,"kill")||starts(cmd,"kill ")){uint32_t pid;if(!parse_pid(cmd+4,&pid)){aurora_puts("usage: kill <pid>\n");return;}if(aurora_kill(pid)<0)aurora_puts("kill: unavailable or not your child\n");else aurora_puts("process terminated\n");return;}
 if(same(cmd,"jobs")){child_jobs(0);return;}
 if(same(cmd,"mouse")){mouse_monitor();return;}
 if(same(cmd,"desktop")){desktop();return;}
 if(same(cmd,"wait all")){child_jobs(1);return;}
 if(same(cmd,"fg")||starts(cmd,"fg ")){
  uint32_t pid=background_pid;const char*p=cmd+2;while(*p==' ')p++;
  if(*p&&!parse_pid(p,&pid)){aurora_puts("usage: fg [pid]\n");return;}
  if(!pid){aurora_puts("fg: no recent background child\n");return;}
  int status=0,result=foreground_wait((int)pid,&status,0);
  if(result<0)aurora_puts("fg: unavailable or not your child\n");
  else{aurora_puts("exit status: ");print_number((uint32_t)status);aurora_puts("\n");}
  if(background_pid==pid)background_pid=0;
  return;
 }
 if(same(cmd,"wait")||starts(cmd,"wait ")){uint32_t pid,timeout;if(!aurora_wait_arguments(cmd+4,&pid,&timeout)){aurora_puts("usage: wait <pid> [milliseconds 0..60000]\n");return;}int status=0,r=aurora_wait_timeout((int)pid,&status,timeout);if(r<0)aurora_puts("wait: unavailable or not your child\n");else if(!r)aurora_puts(timeout?"wait: timeout; process still running\n":"process still running\n");else{if(background_pid==pid)background_pid=0;aurora_puts("exit status: ");print_number((uint32_t)status);aurora_puts("\n");}return;}
 if(same(cmd,"pwd")){char p[128];if(aurora_getcwd(p,sizeof(p))<0)aurora_puts("pwd failed\n");else{aurora_puts(p);aurora_puts("\n");}return;}
 if(starts(cmd,"echo ")){aurora_puts(cmd+5);aurora_puts("\n");return;}
 if(same(cmd,"where")||starts(cmd,"where ")){
  const char*p=cmd+5;while(*p==' ')p++;
  if(!*p){aurora_puts("usage: where <path>\n");return;}
  aurora_file_info_t info;
  if(aurora_stat(p,&info)<0){aurora_puts("where: path not found\n");return;}
  aurora_puts("Path: ");aurora_puts(p);aurora_puts("\nType: ");
  aurora_puts(info.type==2?"directory\n":"file\n");
  aurora_puts("Size: ");print_number(info.size);aurora_puts(" bytes\n");
  return;
 }
 if(same(cmd,"exists")||starts(cmd,"exists ")){
  const char*p=cmd+6;while(*p==' ')p++;
  if(!*p){aurora_puts("usage: exists <path>\n");return;}
  aurora_file_info_t info;
  if(aurora_stat(p,&info)<0){aurora_puts("not found\n");return;}
  aurora_puts(info.type==2?"directory exists\n":"file exists\n");
  return;
 }
 if(same(cmd,"dir")||starts(cmd,"dir ")){
  char cwd[128];const char*p=cmd+3;while(*p==' ')p++;
  if(!*p){if(aurora_getcwd(cwd,sizeof(cwd))<0){aurora_puts("dir: cwd unavailable\n");return;}p=cwd;}
  aurora_file_info_t info;
  if(aurora_stat(p,&info)<0||info.type!=2){aurora_puts("dir: not a directory\n");return;}
  char listing[512];int n=aurora_readdir(p,listing,sizeof(listing)-1u);
  if(n<0){aurora_puts("dir: read failed\n");return;}
  listing[n]=0;aurora_puts(listing);
  if(n&&listing[n-1]!='\n')aurora_puts("\n");
  return;
 }
 if(same(cmd,"ls")||starts(cmd,"ls ")){char out[1024],cwd[128];const char*p=cmd+2;while(*p==' ')p++;if(!*p){if(aurora_getcwd(cwd,sizeof(cwd))<0){aurora_puts("ls failed\n");return;}p=cwd;}int n=aurora_readdir(p,out,sizeof(out)-1);if(n<0)aurora_puts("ls failed\n");else{out[n]=0;aurora_puts(out);}return;}
 if(starts(cmd,"cd ")){if(aurora_chdir(cmd+3)<0)aurora_puts("cd failed\n");return;}
 if(same(cmd,"hexdump")||starts(cmd,"hexdump ")){const char*p=cmd+7;while(*p==' ')p++;if(!*p)aurora_puts("usage: hexdump <file>\n");else hexdump(p);return;}
 if(same(cmd,"wc")||starts(cmd,"wc ")){const char*p=cmd+2;while(*p==' ')p++;if(!*p)aurora_puts("usage: wc <file>\n");else wc(p);return;}
 if(same(cmd,"crc32")||starts(cmd,"crc32 ")){const char*p=cmd+5;while(*p==' ')p++;if(!*p)aurora_puts("usage: crc32 <file>\n");else checksum(p);return;}
 if(same(cmd,"head")||starts(cmd,"head ")||same(cmd,"tail")||starts(cmd,"tail ")){
  int from_end=cmd[0]=='t';const char*usage=from_end?"usage: tail [-n 1..1000] <file>\n":"usage: head [-n 1..1000] <file>\n";
  char*p=cmd+4;uint32_t lines=10;while(*p==' ')p++;
  if(starts(p,"-n ")){p+=3;while(*p==' ')p++;char*number=p;while(*p&&*p!=' ')p++;
   if(!*p){aurora_puts(usage);return;}
   *p++=0;if(!parse_pid(number,&lines)||lines>1000u){aurora_puts(usage);return;}while(*p==' ')p++;
  }
  if(!*p)aurora_puts(usage);else if(from_end)tail(p,lines);else head(p,lines);return;
 }
 if(same(cmd,"more")||starts(cmd,"more ")){const char*p=cmd+4;while(*p==' ')p++;if(!*p)aurora_puts("usage: more <file>\n");else more(p);return;}
 if(starts(cmd,"cat ")){cat(cmd+4);return;}
 if(starts(cmd,"touch ")){if(aurora_touch(cmd+6)<0)aurora_puts("touch failed\n");return;}
 if(starts(cmd,"mkdir ")){if(aurora_mkdir(cmd+6)<0)aurora_puts("mkdir failed\n");return;}
 if(starts(cmd,"rm ")){if(aurora_unlink(cmd+3)<0)aurora_puts("rm failed\n");return;}
 if(starts(cmd,"rmdir ")){if(aurora_rmdir(cmd+6)<0)aurora_puts("rmdir failed\n");return;}
 if(starts(cmd,"write ")){char*p=cmd+6;while(*p&&*p!=' ')p++;if(!*p){aurora_puts("usage: write <file> <text>\n");return;}*p++=0;if(aurora_write_file(cmd+6,p,aurora_strlen(p))<0)aurora_puts("write failed\n");return;}
 if(same(cmd,"exec")||starts(cmd,"exec ")||same(cmd,"run")||starts(cmd,"run ")){
  int background=cmd[0]=='r';aurora_exec_args_t args;
  if(!aurora_exec_arguments(cmd+(background?3:4),!background,&args)){aurora_puts(background?"usage: run <program> [args]\n":"usage: exec [-t milliseconds 1..60000] <program> [args]\n");return;}
  int pid=aurora_spawn(args.program,args.args);
  if(pid<0){aurora_puts(pid==AURORA_SPAWN_PROCESS_LIMIT?"start: process limit reached; use ps, wait, or kill\n":"start failed\n");return;}
  if(background){background_pid=(uint32_t)pid;aurora_puts("Started PID ");print_number((uint32_t)pid);aurora_puts("\n");return;}
  int status=0,result=foreground_wait(pid,&status,args.timeout_ms);
  if(result<0)aurora_puts("exec: wait failed\n");
  else if(status!=0){aurora_puts("exec: exit status ");print_number((uint32_t)status);aurora_puts("\n");}
  return;
 }
 if(cmd[0])aurora_puts("unknown command; type help\n");
}
static int editor_move(uint32_t target){
 if(target>editor.length||aurora_console_move((int32_t)target-(int32_t)editor.cursor)<0)return 0;
 editor.cursor=target;return 1;
}
static void editor_suffix(uint32_t start,int deleted){
 aurora_console_write(editor.text+start,editor.length-start);
 if(deleted)aurora_puts(" ");
 aurora_console_move((int32_t)editor.cursor-(int32_t)editor.length-deleted);
}
int main(void){
 if(aurora_console_mode(1)<0){aurora_puts("shell: console busy\n");return 1;}
 if(aurora_console_color(16)>=0)return 1;
 aurora_console_clear();welcome();prompt();
 while(running){
  char ch;if(aurora_console_read(&ch)<=0){aurora_yield();continue;}
  if(ch=='\n'){
   editor_move(editor.length);aurora_puts("\n");history_push(&history,editor.text);run(editor.text);
   editor=(aurora_editor_t){0};if(running)prompt();
  }else if(ch==AURORA_CTRL_C){
   editor_move(editor.length);aurora_puts("^C\n");
   editor=(aurora_editor_t){0};history.browse=0;prompt();
  }else if(ch==AURORA_CTRL_L){
   if(aurora_console_clear()==0){welcome();prompt();aurora_puts(editor.text);aurora_console_move((int32_t)editor.cursor-(int32_t)editor.length);}
  }else if(ch==AURORA_KEY_UP||ch==AURORA_KEY_DOWN){
   const char*selected=history_move(&history,ch==AURORA_KEY_UP,editor.text);
   if(selected&&editor_move(editor.length)){
    while(editor.length){aurora_puts("\b \b");editor.length--;}
    history_copy(editor.text,selected);editor.length=editor.cursor=aurora_strlen(editor.text);aurora_puts(editor.text);
   }
  }else if(ch=='\t'){
   uint32_t start=editor.cursor;
   if(line_complete(&editor)){history.browse=0;editor_suffix(start,0);}
  }else if(ch==AURORA_KEY_LEFT){if(editor.cursor)editor_move(editor.cursor-1u);
  }else if(ch==AURORA_KEY_RIGHT){if(editor.cursor<editor.length)editor_move(editor.cursor+1u);
  }else if(ch==AURORA_KEY_HOME||ch==AURORA_CTRL_A){editor_move(0);
  }else if(ch==AURORA_KEY_END||ch==AURORA_CTRL_E){editor_move(editor.length);
  }else if(ch==AURORA_KEY_DELETE||ch=='\b'){
   if(ch=='\b'&&(!editor.cursor||!editor_move(editor.cursor-1u)))continue;
   if(line_delete(&editor)){history.browse=0;editor_suffix(editor.cursor,1);}
  }else if(ch>=' '&&ch<=126){
   if(line_insert(&editor,ch)){history.browse=0;editor_suffix(editor.cursor-1u,0);}
  }
 }
 aurora_console_mode(0);aurora_puts("Leaving Ring3 shell.\n");return 0;
}

