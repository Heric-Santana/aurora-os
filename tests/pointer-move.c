#include <pointer.h>
int main(void){
 aurora_pointer_t p={360,200};pointer_move(&p,15,-7);if(p.x!=375||p.y!=193)return 1;
 pointer_move(&p,0x7FFFFFFF,0x7FFFFFFF);if(p.x!=719||p.y!=399)return 2;
 pointer_move(&p,(int32_t)0x80000000u,(int32_t)0x80000000u);if(p.x||p.y)return 3;
 pointer_move(&p,-1,-1);if(p.x||p.y)return 4;
 pointer_move(&p,719,399);if(p.x!=719||p.y!=399)return 5;
 pointer_move(&p,1,1);if(p.x!=719||p.y!=399)return 6;
 return 0;
}
