#ifndef AURORA_FAT_H
#define AURORA_FAT_H
int fat_init(void);
int fat_list_root(void);
int fat_read_root_file(const char *name);
int fat_cat(const char *name);
int fat_cd(const char *name);
void fat_pwd(void);
#endif
