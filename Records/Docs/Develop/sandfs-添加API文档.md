

# 完善API


## 尝试添加unlink判断

- 思路
    - main.c：已知对于map，key为path，value为其禁止的操作类型。如已经有的就是 EACCES , 代表path禁止访问。故这里挑选EPERM作为无权限删除。
        - 这个val的值感觉可以让SANDFS自己定义一系列宏，每个宏代表不同的禁止操作。比如说SANDFS_UNACCESS , SANDFS_UNLINK ...
    ```c
    val = -EPERM;
    memset(key,0,sizeof key);
    strncpy(key,"/home/fs/a.txt",PATH_MAX_SUPP);
    if(ebpf_data_update(ctx,(void*)key,(void*)&val,map_idx,0))
        perror("ebpf_data update UNLINK");
    ```
    - sandfs.c ：同样加一个sandfs_unlink; sandfs_op_t里面添加SANDFS_UNLINK类型 
    ```c
    static int sandfs_unlink(void *ctx)
    {
        DBG("ebpf prog sandfs_unlink!\n");
        char path[PATH_MAX_SUPP] = {0};
        //  读取path
        int ret = get_path(ctx, path);	
        if (!ret) {
            DBG("SANDFS_UNLINK(%s)\n", path);
            //  禁止删除path
            int *val = bpf_map_lookup_elem(&datamap, path);
            if(val && *val == -EPERM){
                DBG("SANDFS_UNLINK(%s): denied\n", path);
                ret = *val;
            }
        }
        return ret;
    }
    ```
    - inode.c ：采集path参数. 通过dentry_path_raw. 采集参数
    ```c
    //  采集path参数
    char path_buf[256] = {0};
	//  我还不知道该怎么获取到全局的路径. 目前感觉是只能获取到的以挂载点为根目录的路径
    char *fn = dentry_path_raw(dentry, path_buf,256);
    //  所以我在这里先写死看，假定一定挂载到/home/fs
	char path_whole[256] = "/home/fs";    
    strcat(path_whole,fn);
    struct sandfs_args args;
    //  存储路径
    args.args[0].size = strlen(path_whole);
	args.args[0].value = (void *)path_whole;
    args.num_args = 1;
    args.op = SANDFS_UNLINK;
    //  检测参数
   	err = sandfs_request_bpf_op(SANDFS_SB(dir->i_sb)->priv, &args);
    if(err < 0)
      goto out;
    ```

- 问题：
    - 关于map：原先是想定义一个新map，每个map对应不同的操作。然后main.c通过bpf_object__find_map_fd_by_name()去寻找不同的map，但是这个sandfs下的libbpf居然没有那个API；并且sandfs也对main.c中的加载做了一点封装。故先作罢，只用一个map。
        - 并且map的数量上限也有限，不知道是否应该对每一个需求都增加一个map
    - 采集参数（dentry_path_raw）的时候只能采集到以挂载点为根目录的路径，我还没想到有什么方法能采集到从根目录开始。所以我暂且在kernel里写死了 /home/fs。（先让流程能运行起来再说）。

- 总结：
    - 大部分时间都在想怎么采集参数，等待编译 ... 
    - 感觉基本上只需要搞清楚流程. 然后仿写sandfs ... 

- 效果
    ![](../images/unlink.png)