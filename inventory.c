/* =========================================================
   inventory.c  —  C data layer (binary file storage)
   ========================================================= */

#include "inventory.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── helpers ─────────────────────────────────────────────── */

static FILE *open_file(const char *mode)
{
    return fopen(INVENTORY_FILE, mode);
}

/* ── public API ──────────────────────────────────────────── */

int c_load_items(Item **out_items)
{
    FILE *fp = open_file("rb");
    if (!fp) {
        /* File doesn't exist yet — treat as empty inventory */
        *out_items = NULL;
        return 0;
    }

    /* Determine number of records */
    fseek(fp, 0, SEEK_END);
    long bytes = ftell(fp);
    rewind(fp);

    if (bytes % (long)sizeof(Item) != 0) {
        fclose(fp);
        fprintf(stderr, "[C] inventory.dat is corrupt (unexpected size).\n");
        *out_items = NULL;
        return -1;
    }

    int count = (int)(bytes / (long)sizeof(Item));
    if (count == 0) {
        *out_items = NULL;
        fclose(fp);
        return 0;
    }

    Item *buf = (Item *)malloc((size_t)count * sizeof(Item));
    if (!buf) {
        fclose(fp);
        return -1;
    }

    if ((int)fread(buf, sizeof(Item), (size_t)count, fp) != count) {
        free(buf);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    *out_items = buf;
    return count;
}

int c_save_items(const Item *items, int len)
{
    FILE *fp = open_file("wb");
    if (!fp) return -1;

    if (len > 0) {
        if ((int)fwrite(items, sizeof(Item), (size_t)len, fp) != len) {
            fclose(fp);
            return -1;
        }
    }

    fclose(fp);
    return 0;
}

int c_add_item(const Item *item)
{
    FILE *fp = open_file("ab");
    if (!fp) {
        /* Try creating the file */
        fp = open_file("wb");
        if (!fp) return -1;
    }

    int ok = (fwrite(item, sizeof(Item), 1, fp) == 1) ? 0 : -1;
    fclose(fp);
    return ok;
}

int c_update_item(int index, const Item *item)
{
    if (index < 0) return -1;

    FILE *fp = open_file("r+b");
    if (!fp) return -1;

    long offset = (long)index * (long)sizeof(Item);
    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }

    int ok = (fwrite(item, sizeof(Item), 1, fp) == 1) ? 0 : -1;
    fclose(fp);
    return ok;
}

int c_delete_item(int index)
{
    Item  *items = NULL;
    int    count = c_load_items(&items);
    if (count < 0) return -1;
    if (index < 0 || index >= count) {
        free(items);
        return -1;
    }

    /* Shift items left */
    for (int i = index; i < count - 1; i++) {
        items[i] = items[i + 1];
    }

    int ok = c_save_items(items, count - 1);
    free(items);
    return ok;
}

int c_next_id(void)
{
    Item *items = NULL;
    int   count = c_load_items(&items);
    if (count <= 0) {
        free(items);
        return 1;
    }

    int max_id = 0;
    for (int i = 0; i < count; i++) {
        if (items[i].id > max_id) max_id = items[i].id;
    }
    free(items);
    return max_id + 1;
}
