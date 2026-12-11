#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"
#include "cart.h"

int main(void) {
    Store store;
    Cart carts[MAX_CARTS] = {0};
    init_store(&store);

    char cmd[32];
    while (scanf("%31s", cmd) == 1) {
        if (strcmp(cmd, "IMPORT") == 0) {
            char filename[128];
            scanf("%127s", filename);
            int imported = import_stock(&store, filename);
            if (imported < 0) {
                printf("ERR FILE_OPEN\n");
            }
            else {
                printf("OK IMPORT %d\n", imported);
            }
        }
        else if (strcmp(cmd, "QUERY") == 0) {
            char pid[MAX_ID];
            scanf("%15s", pid);
            query(find_product(&store, pid));
        }
        else if (strcmp(cmd, "REPORT") == 0) {
            report(&store);
        }
        else if (strcmp(cmd, "PRICE") == 0) {
            char pid[MAX_ID];
            int p;
            scanf("%15s%d", pid, &p);
            price(find_product(&store, pid), p);
        }
        else if (strcmp(cmd, "CART") == 0) {
            char cid[MAX_ID];
            scanf("%15s", cid);
            create_cart(carts, cid);
        }
        else if (strcmp(cmd, "ADD") == 0) {
            char cid[MAX_ID], pid[MAX_ID];
            int qty;
            scanf("%15s %15s %d", cid, pid, &qty);
            add(carts, &store, cid, pid, qty);
        }
        else if (strcmp(cmd, "CHECKOUT") == 0) {
            char cid[MAX_ID];
            scanf("%15s", cid);
            checkout(carts, &store, cid);
        }
        else if (strcmp(cmd, "PROMO") == 0) {
            char a[MAX_ID], b[MAX_ID];
            int n, p;
            scanf("%15s%d%15s%d", a, &n, b, &p);
            promo(&store, a, n, b, p);
        }
        else if (strcmp(cmd, "SAVE") == 0) {
            char filename[128];
            scanf("%127s", filename);
            save_store(&store, filename);
        }
        else if (strcmp(cmd, "LOAD") == 0) {
            char filename[128];
            scanf("%127s", filename);
            if (load_store(&store, filename)) {
                close_all_carts(carts);
            }
        }
        else if (strcmp(cmd, "QUIT") == 0) {
            break;
        }
    }

    free_store(&store);
    printf("BYE\n");
    return 0;
}
