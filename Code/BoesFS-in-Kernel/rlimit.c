/* 内核模块实现rlimit配置 */

#include "boesfs.h"
#include <linux/vmalloc.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/slab.h>

static struct task_struct *limit_write_kthread1 = NULL;
static struct task_struct *limit_write_kthread2 = NULL;

int write_func(void * info){
    char limit_info[LIMIT_INFO_MAX];
    int len;
    struct file *file = NULL;
    mm_segment_t fs_bak;
    loff_t pos;

    if(info == NULL)
        return ERR;

    memcpy(limit_info, info, strlen(info) + 1);

    
    len = strlen(limit_info);
    file = filp_open("/etc/security/limits.conf", O_RDWR|O_APPEND|O_CREAT,0644);

    if(IS_ERR(file)){
        printk("ERROR: Open /etc/security/limits.conf fail!");
        return ERR;
    }

    fs_bak = get_fs(); 
    set_fs(KERNEL_DS);

    pos = file->f_pos;
    vfs_write(file, limit_info, len, &pos);

    filp_close(file,NULL);
    set_fs(fs_bak);

    if(info != NULL)
        kfree(info);

    do_exit(0);
    return 0;
}


int set_user_limits(void * user, int limit){
    char *info1;
    char *info2;
    int pos;

    if(user == NULL)
        return ERR;

    if(limit > RLIMIT_MAX)
        return ERR;

    if((strlen(user) + strlen("hard") + strlen("memlock") + strlen("4096") + 3*strlen("\t") + strlen("\n")) 
        > LIMIT_INFO_MAX)
        return ERR;

    info1 = (char *)kmalloc(LIMIT_INFO_MAX,GFP_KERNEL);
    info2 = (char *)kmalloc(LIMIT_INFO_MAX,GFP_KERNEL);

    sprintf(info1, "%s\thard\tmemlock\t%d\n", user, limit);


    limit_write_kthread1 = kthread_run(write_func, info1, "kthread-boesfs-rlimit1"); 

    sprintf(info2, "%s\tsoft\tmemlock\t%d\n", user, limit);


    limit_write_kthread2 = kthread_run(write_func, info2, "kthread-boesfs-rlimit2"); 

    if (!limit_write_kthread1) {
		printk("kthread_run fail");
		return ERR;
	}
    if (!limit_write_kthread2) {
		printk("kthread_run fail");
		return ERR;
	}
    return 0;
}

// #include "boesfs.h"
// #include "supporter.h"
// #include <linux/types.h>
// #include <linux/uidgid.h>
// #include <linux/user.h>
// #include <uapi/asm-generic/posix_types.h>


/* 
    注：内核模块去改rlimit的方式最终以失败告终
        最终决定修改rlimit配置文件
        以下部分可能只会用于rlimit相关的调试用
        不会再纳入项目功能上
*/

// #include <linux/resource.h>

// int boesfs_setrlimit(pid_t pid){

//     struct rlimit new_rlim = {RLIM_INFINITY, RLIM_INFINITY};

//     struct task_struct * target_task_struct;

//     rcu_read_lock();
//     target_task_struct =  k_find_task_by_vpid(pid);
//     rcu_read_unlock();


//     return k_do_prlimit(target_task_struct, RLIMIT_MEMLOCK, &new_rlim, NULL);

// }

// #include <linux/sched.h>
// typedef typeof(find_task_by_vpid) * find_task_by_vpid_t;
// extern find_task_by_vpid_t k_find_task_by_vpid;

// find_task_by_vpid_t k_find_task_by_vpid = NULL;
// k_find_task_by_vpid = (find_task_by_vpid_t)my_kallsyms_lookup("find_task_by_vpid");

// #include <linux/resource.h>
// typedef typeof(do_prlimit) * do_prlimit_t;
// extern do_prlimit_t k_do_prlimit;

// do_prlimit_t k_do_prlimit = NULL;
// k_do_prlimit = (do_prlimit_t)my_kallsyms_lookup("do_prlimit");


// int boesfs_reset_locked_vm(uid_t uid){
//     int flag = 0;

//     #if defined(CONFIG_PERF_EVENTS) || defined(CONFIG_BPF_SYSCALL)
// 	flag = 1;
//     #endif

//     if(flag==0)
//         return -1;

//     struct user_struct * user;
//     struct kuid_t kuid_test;

//     kuid_test.val = 1000;

//     // user = find_user(uid);
//     user = find_user(kuid_test);

//     printk("%d", user->locked_vm);

//     return 0;

// }

// #include <linux/user.h>
// typedef typeof(find_user) * find_user_t;
// extern find_user_t k_find_user;

// find_user_t k_find_user = NULL;
// k_find_user = (find_user_t)my_kallsyms_lookup("find_user");