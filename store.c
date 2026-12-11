#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

/* 初始化商店狀態 */
void init_store(Store *store) {
    store->products = NULL;
    store->next_batch_id = 1;
    store->revenue = 0;
    store->cogs = 0;
    store->gift_cost = 0;
    store->has_promo = 0;
}

/* 計算某商品目前的總剩餘庫存 */
int get_product_stock(const Product *prod) {
    int total = 0;
    for (const Batch *b = prod->head; b != NULL; b = b->next) {
        total += b->qty;
    }
    return total;
}

/* QUERY <pid> */
void query(const Product *prod) {
    if (prod == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    int total_stock = get_product_stock(prod);

    if (prod->price == -1) {
        printf("QUERY %s %s price=none stock=%d\n", prod->pid, prod->name, total_stock);
    } else {
        printf("QUERY %s %s price=%d stock=%d\n", prod->pid, prod->name, prod->price, total_stock);
    }

    /* 逐一印出所有剩餘批次 (FIFO 順序)；若無庫存則 prod->head 為 NULL，迴圈自動不執行 */
    for (const Batch *batch = prod->head; batch != NULL; batch = batch->next) {
        printf("  #%d qty=%d cost=%d\n", batch->batch_id, batch->qty, batch->unit_cost);
    }
}

/* REPORT */
void report(const Store *store) {
    printf("REPORT\n");

    for (const Product *p = store->products; p != NULL; p = p->next) {
        int stock = 0;
        int value = 0;

        /* 走訪該商品的所有剩餘批次，同時加總數量與成本價值 */
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            stock += b->qty;
            value += b->qty * b->unit_cost;
        }

        /* 只列出庫存大於 0 的商品 */
        if (stock > 0) {
            printf("  %s stock=%d value=%d\n", p->pid, stock, value);
        }
    }

    int profit = store->revenue - store->cogs - store->gift_cost;
    printf("REVENUE %d\n", store->revenue);
    printf("COGS %d\n", store->cogs);
    printf("GIFTCOST %d\n", store->gift_cost);
    printf("PROFIT %d\n", profit);
}

/* PRICE <pid> <price> */
void price(Product *prod, int p) {
    if (prod == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    prod->price = p;
    printf("OK PRICE %s %d\n", prod->pid, p);
}

/* PROMO <A> <N> <B> <P> */
void promo(Store *store, const char *a, int n, const char *b, int p) {
    store->has_promo = 1;
    strcpy(store->promo_a, a);
    store->promo_n = n;
    strcpy(store->promo_b, b);
    store->promo_p = p;
    printf("OK PROMO\n");
}

/* 尋找商品，找不到回傳 NULL */
Product *find_product(Store *store, const char *pid) {
    Product *curr = store->products;
    while (curr != NULL) {
        int cmp = strcmp(curr->pid, pid);
        if (cmp == 0) {
            return curr;    /* 找到了 */
        }
        if (cmp > 0) {
            return NULL;    /* 已經超過該出現的 ASCII 順序，後面不可能有 */
        }
        curr = curr->next;
    }
    return NULL;
}

/* 尋找商品；若不存在則依照 pid 的 ASCII 順序建立並插入 */
static Product *get_or_create_product(Store *store, const char *pid, const char *name) {
    Product *prev = NULL;
    Product *curr = store->products;

    /* 尋找插入位置 (維持 ASCII 遞增順序) */
    while (curr != NULL && strcmp(curr->pid, pid) < 0) {
        prev = curr;
        curr = curr->next;
    }

    /* 若商品已存在，直接回傳 */
    if (curr != NULL && strcmp(curr->pid, pid) == 0) {
        return curr;
    }

    /* 建立新商品節點 */
    Product *new_prod = (Product *)malloc(sizeof(Product));
    if (new_prod == NULL) exit(1);

    strcpy(new_prod->pid, pid);
    strcpy(new_prod->name, name);
    new_prod->price = -1;   /* 新商品尚未設定價格 */
    new_prod->head = NULL;
    new_prod->tail = NULL;
    new_prod->next = curr;

    if (prev == NULL) {
        store->products = new_prod;
    }
    else {
        prev->next = new_prod;
    }

    return new_prod;
}

/* 將新批次接到該商品的尾端 (FIFO) */
static void append_batch(Product *prod, int batch_id, int qty, int unit_cost) {
    Batch *new_batch = (Batch *)malloc(sizeof(Batch));
    if (new_batch == NULL) exit(1);

    new_batch->batch_id = batch_id;
    new_batch->qty = qty;
    new_batch->unit_cost = unit_cost;
    new_batch->next = NULL;

    if (prod->tail == NULL) {
        prod->head = new_batch;
    }
    else {
        prod->tail->next = new_batch;
    }
    prod->tail = new_batch;
}

/* IMPORT <file>：成功回傳匯入批次數，開檔失敗回傳 -1 */
int import_stock(Store *store, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return -1;
    }

    char line[256];
    int count = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        /* 去除換行符號 (\r 或 \n)，保留商品名稱前後可能存在的空白 */
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        char *p1 = strstr(line, "###");
        char *p2 = strstr(p1 + 3, "@@@");
        char *p3 = strstr(p2 + 3, "&&&");

        *p1 = '\0';
        *p2 = '\0';
        *p3 = '\0';

        char *id = line;
        char *name = p1 + 3;
        int qty = atoi(p2 + 3);
        int unit_cost = atoi(p3 + 3);

        Product *prod = get_or_create_product(store, id, name);
        append_batch(prod, store->next_batch_id++, qty, unit_cost);
        count++;
    }

    fclose(fp);
    return count;
}

/* 釋放所有商品與其批次的動態記憶體 (QUIT 時呼叫) */
void free_store(Store *store) {
    Product *curr_prod = store->products;
    while (curr_prod != NULL) {
        Product *next_prod = curr_prod->next;

        Batch *curr_batch = curr_prod->head;
        while (curr_batch != NULL) {
            Batch *next_batch = curr_batch->next;
            free(curr_batch);
            curr_batch = next_batch;
        }

        free(curr_prod);
        curr_prod = next_prod;
    }
    store->products = NULL;
}

/* SAVE <file> */
void save_store(const Store *store, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    /* 先統計商品總數與所有剩餘批次總數 */
    int product_count = 0;
    int batch_count = 0;
    for (const Product *p = store->products; p != NULL; p = p->next) {
        product_count++;
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            if (b->qty > 0) {
                batch_count++;
            }
        }
    }

    /* 1. NEXT_BATCH */
    fprintf(fp, "NEXT_BATCH %d\n", store->next_batch_id);

    /* 2. PRODUCTS (products 串列已按 pid ASCII 順序排列) */
    fprintf(fp, "PRODUCTS %d\n", product_count);
    for (const Product *p = store->products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->pid, p->price);
        fprintf(fp, "%s\n", p->name);
    }

    /* 3. PROMO */
    if (store->has_promo) {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n", store->promo_a, store->promo_n, store->promo_b, store->promo_p);
    } else {
        fprintf(fp, "PROMO 0\n");
    }

    /* 4. TOTALS */
    fprintf(fp, "TOTALS %d %d %d\n", store->revenue, store->cogs, store->gift_cost);

    /* 5. BATCHES (依商品 ID 順序及商品內的 FIFO 順序) */
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (const Product *p = store->products; p != NULL; p = p->next) {
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            if (b->qty > 0) {
                fprintf(fp, "%s %d %d %d\n", p->pid, b->batch_id, b->qty, b->unit_cost);
            }
        }
    }

    fclose(fp);
    printf("OK SAVE\n");
}

/* LOAD <file>：成功回傳 1，開檔失敗回傳 0 */
int load_store(Store *store, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return 0;
    }

    /* 確認開檔成功後，清空現有資料並重置系統狀態 */
    free_store(store);
    init_store(store);

    char header[32];

    /* 1. 讀取 NEXT_BATCH <next_batch_id> */
    fscanf(fp, "%31s %d", header, &store->next_batch_id);

    /* 2. 讀取 PRODUCTS <product_count> */
    int product_count = 0;
    fscanf(fp, "%31s %d", header, &product_count);
    for (int i = 0; i < product_count; i++) {
        char pid[MAX_ID];
        int price;
        fscanf(fp, "%15s %d", pid, &price);

        /* 吃掉 price 後方殘留的換行符號，避免影響接下來的 fgets */
        int ch;
        while ((ch = fgetc(fp)) != '\n' && ch != EOF);

        /* 整行讀取商品名稱以完整保留前後空白 */
        char line_buf[128];
        char name[MAX_NAME] = {0};
        if (fgets(line_buf, sizeof(line_buf), fp) != NULL) {
            line_buf[strcspn(line_buf, "\r\n")] = '\0';
            strncpy(name, line_buf, MAX_NAME - 1);
            name[MAX_NAME - 1] = '\0';
        } else {
            name[0] = '\0';
        }

        Product *prod = get_or_create_product(store, pid, name);
        prod->price = price;
    }

    /* 3. 讀取 PROMO <promo_count> */
    int promo_count = 0;
    fscanf(fp, "%31s %d", header, &promo_count);
    if (promo_count == 1) {
        store->has_promo = 1;
        fscanf(fp, "%15s %d %15s %d",
               store->promo_a, &store->promo_n, store->promo_b, &store->promo_p);
    } else {
        store->has_promo = 0;
    }

    /* 4. 讀取 TOTALS <revenue> <cogs> <gift_cost> */
    fscanf(fp, "%31s %d %d %d",
           header, &store->revenue, &store->cogs, &store->gift_cost);

    /* 5. 讀取 BATCHES <batch_count> */
    int batch_count = 0;
    fscanf(fp, "%31s %d", header, &batch_count);
    for (int i = 0; i < batch_count; i++) {
        char pid[MAX_ID];
        int batch_id, qty, unit_cost;
        fscanf(fp, "%15s %d %d %d", &pid[0], &batch_id, &qty, &unit_cost);

        Product *prod = find_product(store, pid);
        if (prod != NULL) {
            append_batch(prod, batch_id, qty, unit_cost);
        }
    }

    fclose(fp);
    printf("OK LOAD\n");
    return 1;
}
