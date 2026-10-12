#ifndef AURORA_DESKTOP_H
#define AURORA_DESKTOP_H
#include <stdint.h>
enum{DESKTOP_TERMINAL=1,DESKTOP_FILES=2,DESKTOP_SYSTEM=3};
/* Activate only on a fresh left-button press inside a sidebar control. */
static inline int desktop_click(uint32_t previous,uint32_t buttons,uint32_t column,uint32_t row){
 if(!(buttons&1u)||(previous&1u)||column<2u||column>17u)return 0;
 if(row==5u)return DESKTOP_TERMINAL;
 if(row==8u)return DESKTOP_FILES;
 if(row==11u)return DESKTOP_SYSTEM;
 return 0;
}
#endif
