#ifndef AURORA_IO_H
#define AURORA_IO_H
#include <stdint.h>
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void outl(uint16_t p,uint32_t v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static inline uint32_t inl(uint16_t p){uint32_t v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static inline uint16_t inw(uint16_t p){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void insw(uint16_t p,void *dst,uint32_t words){__asm__ volatile("cld; rep insw":"+D"(dst),"+c"(words):"d"(p):"memory");}\nstatic inline void outsw(uint16_t p,const void *src,uint32_t words){__asm__ volatile("cld; rep outsw":"+S"(src),"+c"(words):"d"(p):"memory");}
#endif
