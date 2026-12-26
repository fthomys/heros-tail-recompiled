/* docs/game-notes/saved-games.md has the format. */

#include "save_card.h"

#include <stdlib.h>
#include <string.h>

static const char MAGIC[] = "Sony PS2 Memory Card Format ";
enum {
    PAGE_LENGTH = 0x28, PAGES_PER_CLUSTER = 0x2A, CLUSTERS = 0x30, FIRST_CLUSTER = 0x34, ROOT = 0x3C, LISTS = 0x50, LIST_COUNT = 32,
    PAGE = 512, CHECKS = 16, PAGES = 2, CLUSTER = PAGE * PAGES, IN_A_CLUSTER = CLUSTER / 4,

    ENTRY = 512, MODE = 0x00, LENGTH = 0x04, WHERE = 0x10, IS_FILE = 0x10, IS_FOLDER = 0x20, IS_THERE = 0x8000, MOST_ENTRIES = 1024
};
static const uint32_t TAKEN = 0x80000000, END = 0xFFFFFFFF;

typedef struct {
    const uint8_t *data;
    size_t page;                /* from one page to the next: with the checks behind each or without */
    uint32_t clusters, first;   /* all of them, and where those of files begin */
} Card;

static uint32_t word(const uint8_t *at)
{
    return (uint32_t)at[0] | (uint32_t)at[1] << 8 | (uint32_t)at[2] << 16 | (uint32_t)at[3] << 24;
}

bool save_card_is(const uint8_t *data, size_t size)
{
    return size > PAGE && !memcmp(data, MAGIC, sizeof MAGIC - 1);
}

static bool open_card(Card *card, const uint8_t *data, size_t size)
{
    if (!save_card_is(data, size) || (word(data + PAGE_LENGTH) & 0xFFFF) != PAGE || (word(data + PAGES_PER_CLUSTER) & 0xFFFF) != PAGES)
        return false;
    card->data = data;
    card->clusters = word(data + CLUSTERS);
    card->first = word(data + FIRST_CLUSTER);
    card->page = size / PAGES / (PAGE + CHECKS) >= card->clusters ? PAGE + CHECKS : PAGE;
    return card->clusters && card->first < card->clusters && size / PAGES / card->page >= card->clusters;
}

static bool read_cluster(const Card *card, uint32_t number, uint8_t out[CLUSTER])
{
    if (number >= card->clusters)
        return false;
    for (size_t i = 0; i < PAGES; i++)
        memcpy(out + i * PAGE, card->data + ((size_t)number * PAGES + i) * card->page, PAGE);
    return true;
}

/* What the table says about a cluster of a file: the next one, or END. The table is found by lists of its clusters. */
static uint32_t after(const Card *card, uint32_t cluster)
{
    uint8_t table[CLUSTER];
    const uint32_t list = cluster / IN_A_CLUSTER / IN_A_CLUSTER;
    uint32_t next;

    if (list >= LIST_COUNT || !read_cluster(card, word(card->data + LISTS + 4 * list), table)
        || !read_cluster(card, word(table + 4 * (cluster / IN_A_CLUSTER % IN_A_CLUSTER)), table))
        return END;
    next = word(table + 4 * (cluster % IN_A_CLUSTER));
    return next != END && next & TAKEN ? next & ~TAKEN : END;
}

static uint8_t *read_chain(const Card *card, uint32_t cluster, size_t length)
{
    const size_t count = (length + CLUSTER - 1) / CLUSTER;
    uint8_t *out = count && count <= card->clusters ? malloc(count * CLUSTER) : NULL;

    for (size_t i = 0; out && i < count; i++) {
        if (cluster == END || !read_cluster(card, card->first + cluster, out + i * CLUSTER)) {
            free(out);
            return NULL;
        }
        cluster = after(card, cluster);
    }
    return out;
}

/* The entries of a folder; the first two are itself and the one above. */
static uint8_t *read_folder(const Card *card, uint32_t cluster, uint32_t count)
{
    return count <= MOST_ENTRIES ? read_chain(card, cluster, (size_t)count * ENTRY) : NULL;
}

bool save_card_find(const uint8_t *data, size_t size, size_t length, bool (*take)(const uint8_t *file, void *user), void *user)
{
    Card card;
    uint8_t *root;
    uint32_t folders = 0;
    bool taken = false;

    if (!open_card(&card, data, size))
        return false;
    /* The root has its length only in its own first entry. */
    root = read_folder(&card, word(data + ROOT), 1);
    if (root) {
        folders = word(root + LENGTH);
        free(root);
        root = read_folder(&card, word(data + ROOT), folders);
    }
    for (uint32_t i = 2; root && i < folders && !taken; i++) {
        const uint8_t *folder = root + (size_t)i * ENTRY;
        const uint32_t files = word(folder + LENGTH), mode = word(folder + MODE);
        uint8_t *entries = mode & IS_THERE && mode & IS_FOLDER ? read_folder(&card, word(folder + WHERE), files) : NULL;

        for (uint32_t k = 2; entries && k < files && !taken; k++) {
            const uint8_t *entry = entries + (size_t)k * ENTRY;
            uint8_t *file;

            if (!(word(entry + MODE) & IS_THERE) || !(word(entry + MODE) & IS_FILE) || word(entry + LENGTH) != length)
                continue;
            file = read_chain(&card, word(entry + WHERE), length);
            taken = file && take(file, user);
            free(file);
        }
        free(entries);
    }
    free(root);
    return taken;
}
