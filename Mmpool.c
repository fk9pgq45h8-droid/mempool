#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEM_PAGE_SIZE 0X1000

typedef struct mempool_s {
    int blocksize;
    int freecount;
    char *free_ptr;
    char *mem;
} mempool_t;

int memp_create(mempool_t *m, int block_size) {
    if (!m) return -1;
    m->blocksize = block_size;
    m->freecount = MEM_PAGE_SIZE / block_size;

    m->mem = (char*)malloc(MEM_PAGE_SIZE);
    if (!m->mem) {
        return -2;
    }
    memset(m->mem, 0, MEM_PAGE_SIZE);
    m->free_ptr = m->mem;

    int i = 0;
    char *ptr = m->mem; // 补全了分号
    // 循环次数改为 freecount - 1，因为最后一块要指向 NULL
    for (i = 0; i < m->freecount - 1; i++) {
        *(char**)ptr = ptr + block_size;
        ptr = ptr + block_size;
    }
    *(char**)ptr = NULL; // 最后一个房间指向 NULL
    return 0;
}

int memp_destory(mempool_t *m) {
    if (!m || !m->mem) return -1;
    free(m->mem);
    m->mem = NULL;
    return 0;
}

void *memp_alloc(mempool_t *m) {
    // 这里的逻辑就是：把当前 free_ptr 给用户，然后 free_ptr 跳到它自己肚子里存的那个“下一块”地址
    if (!m || m->freecount == 0 || m->free_ptr == NULL) return NULL;
    
    void *ptr = m->free_ptr;
    m->free_ptr = *(char**)ptr; // 读取肚子里存的“下一个房间”地址
    m->freecount--;
    return ptr;
}

// 修改了参数类型，ptr 应该是 void*
void memp_free(mempool_t *m, void *ptr) {
    if (!m || !ptr) return;
    // 逻辑：把当前 free_ptr 存进刚还回来的这个块里，然后让 free_ptr 指向这个块
    *(char**)ptr = m->free_ptr;
    m->free_ptr = (char*)ptr;
    m->freecount++;
}

int main() {
    mempool_t m;
    memp_create(&m, 32);

    void *p1 = memp_alloc(&m); // 传入 &m
    printf("p1 alloc: %p\n", p1);

    void *p2 = memp_alloc(&m);
    printf("p2 alloc: %p\n", p2);

    void *p3 = memp_alloc(&m);
    printf("p3 alloc: %p\n", p3);

    printf("--- freeing p2 ---\n");
    memp_free(&m, p2); // 释放 p2

    void *p4 = memp_alloc(&m);
    printf("p4 alloc (should be p2's address): %p\n", p4);

    memp_destory(&m);
    return 0;
}
