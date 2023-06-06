#include <linux/filter.h>
#include <linux/bpf.h>
#include <linux/perf_event.h>
#include <linux/bpf_perf_event.h>
#include <linux/poison.h>
#include "supporter.h"
#include "boesfs.h"
#include "ebpf_helper.h"

//  根据type，将上下文src拷贝到bpf prog的栈上(dst)
BPF_CALL_3(bpf_boesfs_read_args, int, type , void * , dst , void * , src)
{
	int ret = -EINVAL;
	int sz = sizeof (union_args_t);
	void *args = &(((boesfs_args_t*)src)->args);
	
	if(type == BOESFS_READ || type == BOESFS_WRITE){
		struct read_boesfs_args *p_dst = dst;
		struct read_boesfs_args *p_src = args;
		ret = probe_kernel_read(p_dst->path, p_src->path,strlen(p_src->path));
		if(unlikely(ret < 0))
			goto err;	
		ret = probe_kernel_read(&(p_dst->len),&(p_src->len),sizeof(int));
		if(unlikely(ret < 0))
			goto err;
		ret = probe_kernel_read(&(p_dst->offset),&(p_src->offset),sizeof(int));
		if(unlikely(ret < 0))
			goto err;
	} else if(type == BOESFS_LOOKUP) {
		struct lookup_boesfs_args *p_dst = dst;
		struct lookup_boesfs_args *p_src = args;
		ret = probe_kernel_read(p_dst->path, p_src->path,strlen(p_src->path));
		if(unlikely(ret < 0))
			goto err;
		ret = probe_kernel_read(&(p_dst->flags),&(p_src->flags),sizeof(int));
		if(unlikely(ret < 0))
			goto err;
	} else if(type == BOESFS_MKDIR) {
		struct mkdir_boesfs_args *p_dst = dst;
		struct mkdir_boesfs_args *p_src = args;
		ret = probe_kernel_read(p_dst->path, p_src->path,strlen(p_src->path));
		if(unlikely(ret < 0))
			goto err;
		ret = probe_kernel_read(&(p_dst->mode),&(p_src->mode),sizeof(int));
		if(unlikely(ret < 0))
			goto err;
	} else if(type == BOESFS_OPEN || type == BOESFS_UNLINK || type == BOESFS_RMDIR) {
		struct open_boesfs_args *p_dst = dst;
		struct open_boesfs_args *p_src = args;
		ret = probe_kernel_read(p_dst->path, p_src->path,strlen(p_src->path));
		if(unlikely(ret < 0))
			goto err;
	} else {
		printk(KERN_INFO "Invalid boesfs_op_t\n");
		goto err;
	}

	return ret;

	err:
		memset(dst,0,sz);
		return ret;
}

static const struct bpf_func_proto bpf_boesfs_read_args_proto = {
	.func		= bpf_boesfs_read_args,
	.gpl_only	= true,
	.ret_type	= RET_INTEGER,
	.arg1_type	= ARG_ANYTHING,
	.arg2_type	= ARG_PTR_TO_MEM, //  ARG_PTR_TO_MEM, 
	.arg3_type  = ARG_PTR_TO_CTX, //  ARG_PTR_TO_CTX,
};




//  作用：去掉最后一个元素
//  /aasd//555b//asdasc/dadads//      ->      /aasd//555b//asdasc
//  会改变path 
static char* skipelem(char *path)
{
    char *ed = path;
    //  找到末尾.
    while(ed+1!=NULL && *(ed+1)!='\0')
        ++ed;
    //  去除末尾的 '/' 
    while(ed > path && *ed == '/'){
        *ed = '\0';
        --ed;
    }
    if(*ed == '\0'){
        return path;
    }
    //  去除本级目录
    while(ed > path && *ed != '/' && *ed != '\0'){
        *ed = '\0';
        --ed;
    }
    //  去掉末尾的 '/'
    if(ed > path){
        *ed = '\0';
        --ed;
    //  如果已经到path的最顶级目录. 令其必须是 '/'
    } else if(ed == path){
        *ed = '/';
        return path;
    } else {
        //  printf("never reach!\n");
    }
    return path;
}


//  依据深度优先原则，查找规则
	//  return null : p_map中 无path以及其父目录的 acl规则
	//  return value : p_map中 path的最深父目录的 acl规则
//  如果该思路可行，后续可能可以优化。
BPF_CALL_2(bpf_boesfs_acl_dfs_path, void* ,p_map , void *,path)
{
	// printk("bpf_boesfs_acl_dfs_path %s\n",path);
	char parent[PATH_MAX_SUPP] = {0};
	probe_kernel_read(parent, path ,strlen(path));
	int depth = 0;
	void *t = NULL;
	//  由深到浅，查询权限
	//  查询到结果 或者 到 '/' 后停止查询 且 至多查找10层
	while(parent[1] != '\0' && t == NULL && (++depth < 10))
	{
		skipelem(parent);
		t = k_bpf_map_lookup_elem_proto->func((void*)p_map,(void*)parent,0,0,0);
		// printk("parent %s t %p\n",parent,t);
	}
	return t;
}

static const struct bpf_func_proto bpf_boesfs_acl_dfs_path_proto = {
	.func		= bpf_boesfs_acl_dfs_path,
	.gpl_only	= true,
	.ret_type	= RET_PTR_TO_MAP_VALUE_OR_NULL,		//  returns a pointer to map elem value or NULL
	.arg1_type  = ARG_CONST_MAP_PTR,				//  const argument used as pointer to bpf_map
	.arg2_type	= ARG_PTR_TO_MAP_KEY,
};



//  设定boesfs bpf prog的helper function
static
const struct bpf_func_proto *boesfs_prog_func_proto(enum bpf_func_id func_id)
{
	switch (func_id) {
	case BPF_FUNC_map_lookup_elem:
		return k_bpf_map_lookup_elem_proto;
	case BPF_FUNC_map_update_elem:
		return k_bpf_map_update_elem_proto;
	case BPF_FUNC_map_delete_elem:
		return k_bpf_map_delete_elem_proto;
	case BPF_FUNC_probe_read:
		return k_bpf_probe_read_proto;
	case BPF_FUNC_ktime_get_ns:
		return k_bpf_ktime_get_ns_proto;
	case BPF_FUNC_get_current_pid_tgid:
		return k_bpf_get_current_pid_tgid_proto;
	case BPF_FUNC_get_current_task:
		return k_bpf_get_current_task_proto;
	case BPF_FUNC_get_current_uid_gid:
		return k_bpf_get_current_uid_gid_proto;
	case BPF_FUNC_get_current_comm:
		return k_bpf_get_current_comm_proto;
	case BPF_FUNC_trace_printk:
		return k_bpf_get_trace_printk_proto();
	case BPF_FUNC_get_smp_processor_id:
		return k_bpf_get_smp_processor_id_proto;
	case BPF_FUNC_get_prandom_u32:
		return k_bpf_get_prandom_u32_proto;
	case BPF_FUNC_perf_event_output:
		return k_bpf_perf_event_output_proto;
	case BPF_FUNC_probe_read_str:
		return k_bpf_probe_read_str_proto;
	// boesfs related
	case BPF_FUNC_boesfs_read_args:
		return &bpf_boesfs_read_args_proto;
	case BPF_FUNC_boesfs_acl_dfs_path:
		return &bpf_boesfs_acl_dfs_path_proto;
	default:
		return NULL;
	}
}

//  the callback is used to customize verifier to restrict eBPF program access to only certain fields within ctx structure with specified size and alignment.
static bool boesfs_prog_is_valid_access(int off, int size, enum bpf_access_type type,
					enum bpf_reg_type *reg_type)
{
	if (off < 0 || off >= sizeof(boesfs_args_t))
		return false;
	//  只读
	if (type != BPF_READ)
		return false;
	//  对齐
	if (off % size != 0)
		return false;
	//  bpf prog对于传入的ctx的访问范围不能超过struct boesfs_args
	if (off + size > sizeof(boesfs_args_t))
		return false;
	return true;
}

//  boesfs_prog_func_proto : 用于修正func id -> func addr
//  is valid access	: 检测bpf prog对于ctx的访问是否越界
static const struct bpf_verifier_ops boesfs_prog_ops = {
	.get_func_proto  = boesfs_prog_func_proto,
	.is_valid_access = boesfs_prog_is_valid_access,
};

//  注册BPF_PROG_TYPE_BOESFS类型
static struct bpf_prog_type_list boesfs_type = {
	.ops	= &boesfs_prog_ops,
	.type	= BPF_PROG_TYPE_BOESFS,
};


int __init boesfs_register_prog_type(void) 
{
	printk("Boesfs Type Prog Registering\n");
	//  头插法	
	struct list_head *new = &(boesfs_type.list_node);

	// printk("new(boesfs_tl.list_node) %p\n",new);
	// printk("prev(bpf_prog_types) %p\n",k_bpf_prog_head);
	// printk("next %p\n",k_bpf_prog_head->next);
	
	// on Linux 4.11
	new->next = k_bpf_prog_head->next;
	new->prev = k_bpf_prog_head;
	k_bpf_prog_head->next = new;

	// on Linux 4.10 and below
	// bpf_register_prog_type(&boesfs_type);


	printk("Boesfs Type Prog Registering finished\n");
	return 0;
}

int __exit boesfs_unregister_prog_type(void)
{
	printk("Beosfs Type Prog Unloading\n");

	struct list_head *del = &(boesfs_type.list_node);
	struct list_head *prev = del->prev;
	WRITE_ONCE(prev->next,del->next);
	del->next = LIST_POISON1;
	del->prev = LIST_POISON2;
  	
	printk("Beosfs Type Prog Unloading finished\n");
	return 0;	
}


