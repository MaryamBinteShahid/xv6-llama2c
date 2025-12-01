// user/shared_mem.h
#ifndef USER_SHARED_MEM_H
#define USER_SHARED_MEM_H

#define REGION_MODEL_WEIGHTS 0
#define REGION_TOKENIZER 1

int shared_mem_store(int region_id, char *data, int size, char *checksum);
int shared_mem_get(int region_id, char **data_out, int *size_out, char *checksum_out);
int shared_mem_is_cached(int region_id);
int shared_mem_copy_to_user(int region_id, char *user_addr);

#endif
