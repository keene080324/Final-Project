#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"
#include "cart.h"

/* 關閉所有購物車（LOAD 成功時呼叫） */
void close_all_carts(Cart carts[]) {
    for (int i = 0; i < MAX_CARTS; i++) {
        carts[i].active = 0;
        carts[i].item_count = 0;
    }
}

/* 尋找開啟中的購物車，找不到或已關閉回傳 NULL */
Cart *find_cart(Cart carts[], const char *cid) {
    for (int i = 0; i < MAX_CARTS; i++) {
        if (carts[i].active && strcmp(carts[i].cid, cid) == 0) {
            return &carts[i];
        }
    }
    return NULL;
}

/* CART <cid> */
void create_cart(Cart carts[], const char *cid) {
    for (int i = 0; i < MAX_CARTS; i++) {
        if (carts[i].active == 0) {
            carts[i].active = 1;
            strcpy(carts[i].cid, cid);
            carts[i].item_count = 0;
            printf("OK CART %s\n", cid);
            return;
        }
    }
}

/* ADD <cid> <pid> <qty> */
void add(Cart carts[], Store *store, const char *cid, const char *pid, int qty) {
    /* 1. 先檢查購物車是否存在 */
    Cart *cart = find_cart(carts, cid);
    if (cart == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    /* 2. 再檢查商品是否存在 */
    Product *prod = find_product(store, pid);
    if (prod == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    /* 3. 找到應插入的 ASCII 順序位置 */
    int pos = 0;
    while (pos < cart->item_count && strcmp(cart->items[pos].pid, pid) < 0) {
        pos++;
    }

    /* 若車內已有該商品則累加數量 */
    if (pos < cart->item_count && strcmp(cart->items[pos].pid, pid) == 0) {
        cart->items[pos].qty += qty;
        printf("OK ADD %s %s %d\n", cid, pid, cart->items[pos].qty);
        return;
    }

    /* 若不存在，將 pos 之後的項目往後移一格再插入 */
    for (int i = cart->item_count; i > pos; i--) {
        cart->items[i] = cart->items[i - 1];
    }

    strcpy(cart->items[pos].pid, pid);
    cart->items[pos].qty = qty;
    cart->item_count++;
    printf("OK ADD %s %s %d\n", cid, pid, qty);
}

/* 從指定商品的最舊批次 (head) 扣除指定數量，回傳這部分貨的總成本 */
static int consume_fifo_stock(Product *prod, int qty_needed) {
    int cost = 0;
    while (qty_needed > 0 && prod->head != NULL) {
        Batch *b = prod->head;
        int take = (b->qty < qty_needed) ? b->qty : qty_needed;

        cost += take * b->unit_cost;
        b->qty -= take;
        qty_needed -= take;

        /* 若該批次已用完，立刻移除並 free，且同步維護 tail */
        if (b->qty == 0) {
            prod->head = b->next;
            if (prod->head == NULL) {
                prod->tail = NULL;
            }
            free(b);
        }
    }
    return cost;
}

/* CHECKOUT <cid> */
void checkout(Cart carts[], Store *store, const char *cid) {
    Cart *cart = find_cart(carts, cid);
    if (cart == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    /* 無論成功或失敗，購物車都會在這次 CHECKOUT 後關閉 */
    cart->active = 0;

    /* 1. 檢查階段 (已按 pid ASCII 順序排列)：先查定價、再查總庫存 */
    for (int i = 0; i < cart->item_count; i++) {
        Product *prod = find_product(store, cart->items[i].pid);
        if (prod->price == -1) {
            printf("ERR NO_PRICE\n");
            return;
        }
        if (get_product_stock(prod) < cart->items[i].qty) {
            printf("ERR INSUFFICIENT %s\n", prod->pid);
            return;
        }
    }

    /* 判斷促銷條件是否達成 */
    int promo_active = 0;
    if (store->has_promo) {
        for (int i = 0; i < cart->item_count; i++) {
            if (strcmp(cart->items[i].pid, store->promo_a) == 0 &&
                cart->items[i].qty >= store->promo_n) {
                promo_active = 1;
                break;
            }
        }
    }

    /* 2. 計算價格並印出收據明細 */
    printf("RECEIPT %s\n", cid);
    int total = 0;
    for (int i = 0; i < cart->item_count; i++) {
        Product *prod = find_product(store, cart->items[i].pid);
        int qty = cart->items[i].qty;
        int price = prod->price;
        int P = 100;

        if (promo_active && strcmp(prod->pid, store->promo_b) == 0) {
            P = store->promo_p;
        }

        int subtotal = (price * qty * P + 50) / 100;
        total += subtotal;

        if (P < 100) {
            printf("  %s x%d @%d *%d%% = %d\n", prod->pid, qty, price, P, subtotal);
        } else {
            printf("  %s x%d @%d = %d\n", prod->pid, qty, price, subtotal);
        }
    }

    /* 3. FIFO 扣除購買商品的庫存並計算 COGS */
    int cost = 0;
    for (int i = 0; i < cart->item_count; i++) {
        Product *prod = find_product(store, cart->items[i].pid);
        cost += consume_fifo_stock(prod, cart->items[i].qty);
    }

    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    /* 4. 計算並發放贈品 (每滿 1000 元 1 個) */
    int gifts_earned = total / 1000;
    int gift_cost = 0;

    if (gifts_earned == 0) {
        printf("GIFT none\n");
    } else {
        int gifts_given = 0;
        for (int g = 0; g < gifts_earned; g++) {
            Product *best_prod = NULL;
            int min_margin = 0;

            /* 掃描所有商品 (已按 pid ASCII 排序)，找出最小 (price - oldest_cost) */
            for (Product *p = store->products; p != NULL; p = p->next) {
                if (p->price != -1 && p->head != NULL) {
                    int margin = p->price - p->head->unit_cost;
                    if (best_prod == NULL || margin < min_margin) {
                        best_prod = p;
                        min_margin = margin;
                    }
                }
            }

            /* 若已無任何符合資格的商品，停止發放 */
            if (best_prod == NULL) {
                break;
            }

            int unit_cost = consume_fifo_stock(best_prod, 1);
            gift_cost += unit_cost;
            gifts_given++;
            printf("GIFT %s @%d\n", best_prod->pid, unit_cost);
        }

        if (gifts_given < gifts_earned) {
            printf("GIFT_SHORT %d\n", gifts_earned - gifts_given);
        }
    }

    /* 5. 計算本筆利潤並更新系統累計帳目 */
    int profit = total - cost - gift_cost;
    printf("PROFIT %d\n", profit);

    store->revenue += total;
    store->cogs += cost;
    store->gift_cost += gift_cost;
}
