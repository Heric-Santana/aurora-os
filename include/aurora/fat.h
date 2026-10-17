#ifndef AURORA_FAT_H
#define AURORA_FAT_H
#include <stdint.h>
#define FAT_PATH_DEPTH 8
#define FAT_OPEN_MAX 32u
typedef struct{uint16_t cluster,stack[FAT_PATH_DEPTH];uint8_t depth;char names[FAT_PATH_DEPTH][13];} fat_cwd_t;
int fat_process_enter(uint32_t pid,fat_cwd_t *saved);
void fat_process_leave(uint32_t pid,const fat_cwd_t *saved);
int fat_process_inherit(uint32_t pid);
void fat_process_release(uint32_t pid);
typedef struct{uint32_t size,type;} aurora_file_info_t;
int fat_stat(const char*path,aurora_file_info_t*out);
int fat_copy_file(const char*source,const char*destination);
int fat_rename(const char*source,const char*destination);
typedef struct{uint32_t size,lba;uint16_t cluster,offset;uint8_t active;} fat_file_ref_t;
int fat_file_open(const char *path,fat_file_ref_t *ref);
int fat_file_read(const fat_file_ref_t *ref,uint32_t offset,uint8_t *buffer,uint32_t capacity,uint32_t *count);
void fat_file_close(fat_file_ref_t *ref);
int fat_init(void);
int fat_list_root(void);
int fat_list_dir_text(const char *path,char *buffer,uint32_t capacity,uint32_t *size);
int fat_read_root_file(const char *name);
int fat_read_file(const char *path,uint8_t *buffer,uint32_t capacity,uint32_t *size);
int fat_cat(const char *name);
int fat_cd(const char *name);
void fat_pwd(void);
int fat_touch(const char *name);
int fat_mkdir(const char *name);
int fat_write_file(const char *name,const char *text);
int fat_write_bytes(const char *name,const uint8_t *data,uint32_t length);
int fat_rm(const char *path);
int fat_rmdir(const char *path);
int fat_getcwd_text(char *buffer,uint32_t capacity);
#endif

