#ifndef CART_H
#define CART_H

#include "store.h"

#define MAX_CARTS 10
#define MAX_CART_ITEMS 100

/* 購物車內的單一商品項目 */
typedef struct {
    char pid[MAX_ID];
    int qty;
} CartItem;

/* 單一購物車 */
typedef struct {
    int active;         /* 1 代表開啟中，0 代表未使用或已關閉 */
    char cid[MAX_ID];
    CartItem items[MAX_CART_ITEMS];
    int item_count;
} Cart;

/* 函式宣告 */
void close_all_carts(Cart carts[]);
Cart *find_cart(Cart carts[], const char *cid);
void create_cart(Cart carts[], const char *cid);
void add(Cart carts[], Store *store, const char *cid, const char *pid, int qty);
void checkout(Cart carts[], Store *store, const char *cid);

#endif
