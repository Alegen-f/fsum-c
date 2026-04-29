#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <stdint.h>

uint32_t crc32_table[256];

void init_crc32_table(){
    uint32_t polynomial = 0xEDB88320;
    
    for (uint32_t i = 0; i < 256; ++i){
        uint32_t crc = i;
        
        for (uint32_t j = 0; j < 8; ++j){ 
            if (crc & 1){
                crc = (crc >> 1) ^ polynomial;
            } else {
                crc >>=1;
            }
        }
        crc32_table[i] = crc;
    }
}

uint32_t calculate_crc32_file(const char *path){
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;

    uint32_t crc = 0xFFFFFFFF;
    unsigned char buffer[8192];
    size_t bytes_read;
    
    while ((bytes_read = fread(buffer, 1, sizeof(buffer),fp)) > 0){
        for (size_t i = 0; i < bytes_read; ++i){
            uint8_t table_index = (crc ^ buffer[i]) & 0xFF;
            crc = (crc >> 8) ^ crc32_table[table_index];
        }
    }

    fclose(fp);
    return crc ^ 0xFFFFFFFF; 
}

void output(struct stat *st, char path[]){
    uint32_t hash = calculate_crc32_file(path);
    printf("[%08x]\t[%12ld]\t%s\n", hash, (long)st->st_size, path);
}

void walk_dir(const char* name){
    DIR *dir;
    struct dirent *entry;
    struct stat st;

    if (!(dir = opendir(name)))
        return;

    while ((entry = readdir(dir)) != NULL){
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", name, entry->d_name);

        if (stat(path, &st) == -1) continue;

        if (S_ISDIR(st.st_mode)){
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;
            walk_dir(path);
        } else {
            output(&st, path);
        }
    }
    closedir(dir);
}

int main(int argc, char *argv[]){

    init_crc32_table();

    if (argc < 2){
        printf("Using: %s <dirent>\n", argv[0]);
        return 1;
    }

    walk_dir(argv[1]);
    return 0; 
}