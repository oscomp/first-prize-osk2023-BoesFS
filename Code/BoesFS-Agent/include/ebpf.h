/* EBPF library */
#ifndef __LIBEBPF_H
#define __LIBEBPF_H

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

#define PASSTHRU 1
#define RETURN 0
#define UPCALL -ENOSYS

#ifndef MAX_MAPS
#undef MAX_MAPS
#define MAX_MAPS 32
#endif

#define BOESFS_READ 	0
#define BOESFS_WRITE 	1
#define BOESFS_LOOKUP	2
#define BOESFS_OPEN	3
#define BOESFS_MKDIR	4
#define BOESFS_UNLINK	5
#define BOESFS_RMDIR	6
#define BOESFS_DEFAULT	7

typedef struct ebpf_context {
        int ctrl_fd;
        int data_fd[MAX_MAPS];
}ebpf_ctxtext_t;

/* init/finalize */
ebpf_ctxtext_t* ebpf_init(char *filename);
void ebpf_fini(ebpf_ctxtext_t *main);
int read_acl(ebpf_ctxtext_t *ctx, char *model_file, char *rule_file, char *err, char *elf);

/* Data handling abstractions */
int ebpf_data_next(ebpf_ctxtext_t *context, void *key, void *next, int idx);
int ebpf_data_lookup(ebpf_ctxtext_t *context, void *key, void *val, int idx);
int ebpf_data_update(ebpf_ctxtext_t *context, void *key, void *val, int idx,
		int overwrite);
int ebpf_data_delete(ebpf_ctxtext_t *context, void *key, int idx);

#endif
