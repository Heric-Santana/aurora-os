#ifndef AURORA_ELF_H
#define AURORA_ELF_H
int elf_load_process(const char *path);
int elf_load_process_args(const char *path,const char *args);
#endif
