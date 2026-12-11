#ifndef STORE_H
#define STORE_H

#define MAX_ID 16
#define MAX_NAME 32

/* 批次節點 (FIFO) */
typedef struct Batch {
    int batch_id;
    int qty;
    int unit_cost;
    struct Batch *next;
} Batch;

/* 商品節點 (依 pid ASCII 順序排列) */
typedef struct Product {
    char pid[MAX_ID];    /* 1-15 字元 + '\0' */
    char name[MAX_NAME]; /* 1-31 字元 + '\0' */
    int price;           /* -1 代表尚未設定價格 */
    Batch *head;         /* 最舊的批次 (FIFO 出口) */
    Batch *tail;         /* 最新的批次 (FIFO 入口) */
    struct Product *next;
} Product;

/* 系統全域狀態 */
typedef struct Store {
    Product *products;  /* 商品 linked list 的開頭 */
    int next_batch_id;  /* 全域遞增的批次編號，初始為 1 */
    int revenue;        /* 累計營收 (REVENUE) */
    int cogs;           /* 累計銷貨成本 (COGS) */
    int gift_cost;      /* 累計贈品成本 (GIFTCOST) */
    int has_promo;      /* 1 代表已promo，0 代表未promo */
    char promo_a[MAX_ID];
    int promo_n;
    char promo_b[MAX_ID];
    int promo_p;
} Store;

/* 函式宣告 */
void init_store(Store *store);
int get_product_stock(const Product *prod);
void query(const Product *prod);
void report(const Store *store);
void price(Product *prod, int p);
void promo(Store *store, const char *a, int n, const char *b, int p);
Product *find_product(Store *store, const char *id);
int import_stock(Store *store, const char *filename);
void free_store(Store *store);
void save_store(const Store *store, const char *filename);
int load_store(Store *store, const char *filename);

#endif
