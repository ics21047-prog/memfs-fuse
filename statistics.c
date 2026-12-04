#include "statistics.h"
#include "dir.h"
#include "node.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/* Recursive helper function */
static void collect_node_statistics(struct node *node,
                                    struct fs_statistics *stats) {
  if (node == NULL)
    return;
  rwmutex_read_lock(&node->lock);

  if (S_ISREG(node->vstat.st_mode)) {
    stats->files++;
    stats->total_bytes += node->vstat.st_size;
    rwmutex_read_unlock(&node->lock);
  } else if (S_ISLNK(node->vstat.st_mode)) {
    stats->symlinks++;
    rwmutex_read_unlock(&node->lock);
  } else if (S_ISDIR(node->vstat.st_mode)) {
    stats->directories++;

    struct direntry *entry = (struct direntry *)node->data;

    rwmutex_read_unlock(&node->lock);
    while (entry != NULL) {
      collect_node_statistics(entry->node, stats);
      entry = entry->next;
    }
  } else {
    rwmutex_read_unlock(&node->lock);
  }
}

/* Collect and print filesystem statistics */
void collect_statistics(struct node *root) {
  struct fs_statistics stats = {0};

  /* Traverse the filesystem from its root */
  collect_node_statistics(root, &stats);

  /* Print the collected statistics */
  fprintf(stderr,
          "[MEMFS STATS] Files: %zu, "
          "Directories: %zu, "
          "Symlinks: %zu, "
          "Total bytes: %lu\n",
          stats.files, stats.directories, stats.symlinks, stats.total_bytes);
}
