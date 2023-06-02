#include "boesfs.h"
#include "supporter.h"
#include <asm/siginfo.h>
#include <linux/signal.h>
#include <linux/types.h>

// 实现传入给定pid，然后能kill掉某进程
int boesfs_kill(pid_t pid){

    struct siginfo info;
    int ret;

	info.si_signo = SIGKILL;
	info.si_errno = 0;
	info.si_code = SI_KERNEL;
	info.si_pid = task_tgid_vnr(current);
	info.si_uid = from_kuid_munged(current_user_ns(), current_uid());

    if(pid>0){
        rcu_read_lock();
		ret = k_kill_pid_info(SIGKILL, &info, find_vpid(pid));
		rcu_read_unlock();
        return ret;
    }
    else
        return -1;
}

// #include <uapi/asm-generic/siginfo.h>
// #include <linux/types.h>

// typedef int (*kill_pid_info_t)(int sig, struct siginfo *info, pid_t pid);
// extern kill_pid_info_t k_kill_pid_info;
// kill_pid_info_t k_kill_pid_info = NULL;
// k_kill_pid_info = (kill_pid_info_t)my_kallsyms_lookup("kill_pid_info");