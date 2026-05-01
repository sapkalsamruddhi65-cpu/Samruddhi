#ifndef INVENTORY_H
#define INVENTORY_H

/* =========================================================
   inventory.h  —  C data layer for Hybrid Inventory Manager
   ========================================================= */

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>   /* size_t */

#define MAX_NAME_LEN   64
#define MAX_CAT_LEN    32
#define INVENTORY_FILE "inventory.dat"

/* ── Core record ─────────────────────────────────────────── */
typedef struct {
    int    id;
    char   name[MAX_NAME_LEN];
    char   category[MAX_CAT_LEN];
    int    quantity;
    double price;
} Item;

/* ── C-layer CRUD (file I/O) ─────────────────────────────── */

/*
 * Load all items from INVENTORY_FILE into *out_items.
 * Caller must free(*out_items).
 * Returns number of items loaded, or -1 on error.
 */
int  c_load_items(Item **out_items);

/*
 * Persist the items array (len entries) to INVENTORY_FILE.
 * Returns 0 on success, -1 on error.
 */
int  c_save_items(const Item *items, int len);

/*
 * Append one new item to INVENTORY_FILE.
 * Returns 0 on success, -1 on error.
 */
int  c_add_item(const Item *item);

/*
 * Overwrite the record at position `index` (0-based) in the file.
 * Returns 0 on success, -1 on error.
 */
int  c_update_item(int index, const Item *item);

/*
 * Remove the record at position `index` (0-based) from the file
 * by rewriting the file without that record.
 * Returns 0 on success, -1 on error.
 */
int  c_delete_item(int index);

/*
 * Return the next unique ID (max existing ID + 1, or 1 if empty).
 */
int  c_next_id(void);

#ifdef __cplusplus
}
#endif

#endif /* INVENTORY_H */
