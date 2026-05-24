#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#define PAGE_SIZE      4096
#define MP_ALIGNMENT   16

// 数值向上对齐
#define mp_align(n, alignment) \
    (((n) + (alignment - 1)) & ~(alignment - 1))

// 地址向上对齐
#define mp_align_ptr(p, alignment) \
    (void*)((((size_t)(p)) + (alignment - 1)) & ~(alignment - 1))


// small block node

struct mp_node_s
{
    unsigned char* end;     // block结束地址
    unsigned char* last;    // 当前分配到哪里

    struct mp_node_s* next;

    int quote;              // 引用计数
    int failed;             // 分配失败次数
};



// large memory node
struct mp_large_s
{
    struct mp_large_s* next;

    size_t size;

    void* alloc;
};



// memory pool

struct mp_pool_s
{
    struct mp_large_s* large;

    struct mp_node_s* head;

    struct mp_node_s* current;
};



// aligned alloc wrapper

static inline void* mp_alloc_align(size_t size)
{
    return _aligned_malloc(size, MP_ALIGNMENT);
}

static inline void mp_free_align(void* p)
{
    _aligned_free(p);
}



// API
struct mp_pool_s* mp_create_pool(size_t size);

void mp_destroy_pool(struct mp_pool_s* pool);

void* mp_malloc(struct mp_pool_s* pool, size_t size);

void* mp_calloc(struct mp_pool_s* pool, size_t size);

void mp_free(struct mp_pool_s* pool, void* p);

void mp_reset_pool(struct mp_pool_s* pool);

void monitor_mp_pool(struct mp_pool_s* pool, const char* tag);



// reset pool

void mp_reset_pool(struct mp_pool_s* pool)
{
    struct mp_large_s* large;
    struct mp_node_s* cur;

    // 释放large
    for (large = pool->large;large;large = large->next)
    {
        if (large->alloc)
        {
            mp_free_align(large->alloc);

            large->alloc = NULL;
            large->size = 0;
        }
    }

    pool->large = NULL;

    pool->current = pool->head;

    // 重置small block
    for (cur = pool->head;cur;cur = cur->next)
    {
        if (cur == pool->head)
        {
            cur->last =
                (unsigned char*)pool+ sizeof(struct mp_pool_s)+ sizeof(struct mp_node_s);
        }
        else
        {
            cur->last =(unsigned char*)cur+ sizeof(struct mp_node_s);
        }

        cur->quote = 0;

        cur->failed = 0;
    }
}


// create pool

struct mp_pool_s* mp_create_pool(size_t size)
{
    struct mp_pool_s* pool;

    // 至少一页
    if (size < PAGE_SIZE)
    {
        size = PAGE_SIZE;
    }

    // 向上页对齐
    size = mp_align(size, PAGE_SIZE);

    pool = (struct mp_pool_s*)mp_alloc_align(size);

    if (pool == NULL)
    {
        return NULL;
    }

    memset(pool, 0, size);

    pool->large = NULL;

    // 第一个block
    pool->head =pool->current =(struct mp_node_s*)((unsigned char*)pool+ sizeof(struct mp_pool_s));

    pool->head->next = NULL;

    pool->head->quote = 0;

    pool->head->failed = 0;

    pool->head->last =(unsigned char*)pool+ sizeof(struct mp_pool_s)+ sizeof(struct mp_node_s);

    pool->head->end =(unsigned char*)pool + PAGE_SIZE;

    return pool;
}


// destroy pool
void mp_destroy_pool(struct mp_pool_s* pool)
{
    struct mp_large_s* large;
    struct mp_node_s* cur;
    struct mp_node_s* next;

    // 释放large
    for (large = pool->large;large;large = large->next)
    {
        if (large->alloc)
        {
            mp_free_align(large->alloc);
        }
    }

    // 释放额外small block
    cur = pool->head->next;

    while (cur)
    {
        next = cur->next;

        mp_free_align(cur);

        cur = next;
    }

    // 释放pool第一页
    mp_free_align(pool);
}



// malloc large
void* mp_malloc_large(struct mp_pool_s* pool,size_t size)
{
    unsigned char* big_addr;

    big_addr =(unsigned char*)mp_alloc_align(size);

    if (big_addr == NULL)
    {
        return NULL;
    }

    struct mp_large_s* large;

    int n = 0;

    // 尝试复用large节点
    for (large = pool->large;large;large = large->next)
    {
        if (large->alloc == NULL)
        {
            large->alloc = big_addr;

            large->size = size;

            return big_addr;
        }

        if (n++ > 3)
        {
            break;
        }
    }

    // 新建large节点
    large = (struct mp_large_s*)mp_malloc(pool,sizeof(struct mp_large_s));

    if (large == NULL)
    {
        mp_free_align(big_addr);

        return NULL;
    }

    large->alloc = big_addr;

    large->size = size;

    large->next = pool->large;

    pool->large = large;

    return big_addr;
}



// alloc new block

void* mp_malloc_block(struct mp_pool_s* pool, size_t size)
{
    unsigned char* block;

    block =(unsigned char*)mp_alloc_align(PAGE_SIZE);

    if (block == NULL)
    {
        return NULL;
    }

    memset(block, 0, PAGE_SIZE);

    struct mp_node_s* new_node =(struct mp_node_s*)block;

    new_node->end =block + PAGE_SIZE;

    new_node->next = NULL;

    new_node->failed = 0;

    new_node->quote = 1;

    // 对齐后的可用地址
    unsigned char* ret_addr =(unsigned char*)mp_align_ptr(block + sizeof(struct mp_node_s),MP_ALIGNMENT);

    new_node->last =ret_addr + size;

    // 找尾节点
    struct mp_node_s* cur;
    struct mp_node_s* current;

    current = pool->current;

    for (cur = current;cur->next; cur = cur->next)
    {
        if (cur->failed++ > 4)
        {
            current = cur->next;
        }
    }

    cur->next = new_node;

    pool->current = current;

    return ret_addr;
}



// malloc

void* mp_malloc( struct mp_pool_s* pool,size_t size)
{
    if (size == 0)
    {
        return NULL;
    }

    // large
    if (size > PAGE_SIZE - sizeof(struct mp_node_s))
    {
        return mp_malloc_large(pool, size);
    }

    // small
    struct mp_node_s* cur;

    unsigned char* mem_addr;

    cur = pool->current;

    while (cur)
    {
        mem_addr =(unsigned char*)mp_align_ptr(cur->last,MP_ALIGNMENT);

        if ((size_t)(cur->end - mem_addr) >= size)
        {
            cur->quote++;

            cur->last =mem_addr + size;

            return mem_addr;
        }

        cur = cur->next;
    }

    // 扩容
    return mp_malloc_block(pool, size);
}


// calloc

void* mp_calloc( struct mp_pool_s* pool, size_t size)
{
    void* p = mp_malloc(pool, size);

    if (p)
    {
        memset(p, 0, size);
    }

    return p;
}


// free

void mp_free( struct mp_pool_s* pool,void* p)
{
    struct mp_large_s* large;

    // large
    for (large = pool->large;large;large = large->next)
    {
        if (p == large->alloc)
        {
            mp_free_align(large->alloc);

            large->alloc = NULL;

            large->size = 0;

            return;
        }
    }

    // small
    struct mp_node_s* cur;

    for (cur = pool->head;cur;cur = cur->next)
    {
        if ((unsigned char*)p>= (unsigned char*)cur&&(unsigned char*)p<= cur->end)
        {
            cur->quote--;

            // 整块空闲
            if (cur->quote == 0)
            {
                if (cur == pool->head)
                {
                    cur->last =
                        (unsigned char*)pool+ sizeof(struct mp_pool_s)+ sizeof(struct mp_node_s);
                }
                else
                {
                    cur->last =(unsigned char*)cur + sizeof(struct mp_node_s);
                }

                cur->failed = 0;

                pool->current =
                    pool->head;
            }

            return;
        }
    }
}



// monitor

void monitor_mp_pool( struct mp_pool_s* pool, const char* tag)
{
    printf("\n\n");
    printf("========== %s ==========\n",tag);

    struct mp_node_s* cur;

    int i = 0;

    for (cur = pool->head; cur;cur = cur->next)
    {
        i++;

        size_t used;
        size_t remain;

        if (cur == pool->head)
        {
            used = cur->last - (unsigned char*)pool;
        }
        else
        {
            used = cur->last  - (unsigned char*)cur;
        }

        remain = cur->end - cur->last;

        printf(
            "small block[%02d] "
            "used=%zu "
            "remain=%zu "
            "quote=%d "
            "failed=%d",
            i,
            used,
            remain,
            cur->quote,
            cur->failed
        );

        if (pool->current == cur)
        {
            printf("  <-- current");
        }

        printf("\n");
    }

    struct mp_large_s* large;

    i = 0;

    for (large = pool->large; large; large = large->next)
    {
        if (large->alloc)
        {
            i++;

            printf(
                "large block[%02d] "
                "size=%zu\n",
                i,
                large->size
            );
        }
    }

    printf("==============================\n\n");
}


int main()
{
    struct mp_pool_s* p = mp_create_pool(PAGE_SIZE);

    monitor_mp_pool( p, "create pool");

    // 申请512 * 30
    void* mp[30];

    for (int i = 0;i < 30;i++)
    {
        mp[i] =mp_malloc(p, 512);
    }

    monitor_mp_pool(p,"malloc 512 * 30");

    // 释放
    for (int i = 0; i < 30;i++)
    {
        mp_free(p, mp[i]);
    }

    monitor_mp_pool( p, "free 512 * 30");

    // calloc测试
    for (int i = 0; i < 50; i++)
    {
        char* pp =(char*)mp_calloc(p, 32);

        for (int j = 0; j < 32; j++)
        {
            if (pp[j] != 0)
            {
                printf("calloc error\n");

                return -1;
            }
        }
    }

    monitor_mp_pool(
        p,
        "calloc 32 * 50");

    // 小块测试
    for (int i = 0; i < 50;  i++)
    {
        mp_malloc(p, 3);
    }

    monitor_mp_pool(  p, "malloc 3 * 50");

    // large测试
    void* pp[10];

    for (int i = 0; i < 10; i++)
    {
        pp[i] = mp_malloc(p, 5120);
    }

    monitor_mp_pool( p, "malloc 5120 * 10");

    for (int i = 0; i < 10; i++)
    {
        mp_free(p, pp[i]);
    }

    monitor_mp_pool( p, "free 5120 * 10");

    // reset
    mp_reset_pool(p);

    monitor_mp_pool(
        p,
        "reset pool");

    // 再次申请
    for (int i = 0; i < 100;  i++)
    {
        mp_malloc(p, 256);
    }

    monitor_mp_pool(  p,   "malloc 256 * 100");

    mp_destroy_pool(p);

    return 0;
}