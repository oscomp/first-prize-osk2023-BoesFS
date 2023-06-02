# BoesFS-in-Kernel开发文档

## 1 BoesFS-in-Kernel总体介绍

![BoesFS](../images/BoesFS-in-Kernel/BoesFS-in-Kernel.png)

BoesFS-in-Kernel是BoesFS项目的内核驱动部分，以一个可以动态插入（insmod）和卸载（rmmod）的内核模块的形式实现。BoesFS-in-Kernel为BoesFS项目提供了包括如下支持：

- **充当文件系统中间层**。BoesFS-in-Kernel注册为一个介于虚拟文件系统（VFS）到基础文件系统（BFS）的内核文件系统，充当了中间层，这使得BoesFS项目能够拦截所有VFS请求，从而来进行检查和拒绝操作。
- **提供和BoesFS-Agent交互的接口**。BoesFS-Agent通过mount系统调用来和BoesFS-in-Kernel进行交互，每次mount操作都可以创建一个新的文件系统沙盒层，mount的时候BoesFS-Agent将用户传来的操作参数选项传递给BoesFS-in-Kernel进行解析，BoesFS-in-Kernel将解析的结果存放在超级块中。
- **提供和BoesFS-Check-Module交互的接口**。BoesFS-in-Kernel约定了和BoesFS-Check-Module进行交互的参数格式，并提供运行BoesFS-Check-Module的入口函数，并向BoesFS-Check-Module传递所采集的参数，BoesFS-Check-Module会将检查结果返回给BoesFS-in-Kernel。
- **提供eBPF支持**。BoesFS-in-Kernel定义了全新的eBPF字节码类型，定义系列所需要的eBPF工具函数集、验证函数等。在插入内核模块的时候动态注册该eBPF字节码类型到内核中，在卸载内核模块的时候动态从内核中注销该eBPF字节码类型。
- **从最底层对象采集VFS接口函数的参数**。所有的用户态程序的VFS请求经过内核函数调用链，最终会来到VFS最底层的四个抽象对象（super block、file、dentry和inode）的操作方法。BoesFS-in-Kernel充当中间层，实现从虚拟文件系统（VFS）到基础文件系统（BFS）的VFS接口函数的请求转发。在转发过程中，BoesFS-in-Kernel能够按照和BoesFS-Check-Module约定的参数格式对VFS请求的参数做采集工作。
- **提供内核模块动态化插入和卸载的支持**。在Linux 4.11上，BoesFS-in-Kernel进行了可动态插入和卸载的内核模块的方式的探索。动态模块化的方式为拓展BoesFS-in-Kernel的功能提供了便利，极大方便BoesFS-in-Kernel的开发，避免每次修改带来的冗杂的内核编译，同时极大方便了用户的使用。提供的支持主要包括内核符号查找、eBPF字节码类型的动态注册等。
- **提供审计日志输出**。根据BoesFS-Agent传来的用户选项，包括：是否开启日志、输出日志的路径等，BoesFS-in-Kernel可以选择将所有被拒绝的VFS请求输出到审计日志，可供运行沙盒层的非特权用户进行查看。
- **提供终止异常进程**。根据BoesFS-Agent传来的用户选项，包括：是否开启此功能，拒绝次数的上限等，BoesFS-in-Kernel会从内核层直接向拒绝次数达到上限的程序（恶意程序）发送终止信号，停止该进程的运行。
- **提供修改用户的资源限制**。根据Linux的进程资源限制，进程默认的可锁内存区域为64KB，并且非特权用户不可以提高其上限值，BoesFS项目面向所有用户，因此在挂载BoesFS-in-Kernel项目的时候会根据挂载传入的参数，包括：用户名，可锁内存区域大小对进程资源限制进行修改。

## 2 BoesFS

### BoesFS层的设计思路

![BoesFS](../images/BoesFS-in-Kernel/BoesFS.png)BoesFS是BoesFS-in-Kernel的第一个子模块，总体的设计架构图如上图所示，主要实现了BoesFS-in-Kernel的如下功能：①充当文件系统中间层、②提供和BoesFS-Agent交互的接口、③提供和BoesFS-Check-Module交互的接口、④提供参数采集、⑤提供审计日志输出、⑥提供终止异常进程、⑦修改用户资源限制。

![BoesFS](../images/BoesFS-in-Kernel/BoesFS1.png)

如上图所示，BoesFS Agent加载检查模块进入内核后，会通过mount系统调用挂载一个BoesFS层，同时会把检查模块的fd以及用户的其他参数（数据格式参考解析Agent传入数据实现一节）通过mount系统调用的参数传给BoesFS的解析程序parse中。parse负责对Agent的参数进行解析，并将参数解析的结果放在可以唯一标识一个BoesFS层的超级块中。每次mount都会创建一个新的BoesFS层，标识不同的BoesFS层是通过BoesFS层的超级块来实现的。

![BoesFS](../images/BoesFS-in-Kernel/BoesFS2.png)

不可信的应用程序执行文件操作，考虑如下两个场景：在bash里ls命令查找文件，或者在想通过write()系统调用来写文件。所有的这些文件操作首先会经过VFS层，通过调用链，最终分别来到inode operations的lookup函数接口和file opeartions的write函数接口。根据VFS的特点，VFS会调用某个具体的底层文件系统的实现。而BoesFS则充当了这个缓冲层，在VFS和底层文件系统的函数间做了简单的抽象和封装。这允许我们在 BoesFS层获取到VFS所有文件请求的全部参数，从而开展参数的检查和拒绝或允许访问的操作。

![BoesFS](../images/BoesFS-in-Kernel/BoesFS3.png)

如上图中所示，在BoesFS中，各个抽象对象都和底层BFS建立了映射和联系。BoesFS的超级块和BFS的超级块耦合，BoesFS的file对象和BFS的file对象耦合，BoesFS的dentry对象和BFS的path对象耦合、BoesFS的inode对象和BFS的inode对象耦合。相互耦合的对象之间的接口函数的实现也会类似对应。根据Linux fs对这些抽象对象的实现，我们能够通过这个映射关系，从在BoesFS层的VFS文件请求的参数，例如file对象、dentry对象获取到被访问对象的绝对路径名，这也项目参数采集部分的一个重点和难点。

![BoesFS](../images/BoesFS-in-Kernel/BoesFS4.png)

收集到的参数lookup_args和write_args，会被传入到字节码检查模块，根据预先设定的规则进行访问控制的判断。如果lookup合法，字节码检查模块会返回一个allow给BoesFS层，BoesFS层会将lookup操作放行，调用BFS对应实现的方法来实现该文件lookup操作。如果write非法，字节码检查模块会返回一个deny给BoesFS层，BoesFS层会将write操作终止，不会调用BFS对应实现的write方法，不会到达底层文件系统层。显然这些操作都是在内核完成的，所有的结果都是对用户或者说对BoesFS-Agent是透明的。BoesFS为此提供了审计功能，允许BoesFS-Agent传入指定选项，并根据用户指定的选项，选择是否终止该不可信程序或者是否输出审计日志，莱使用户更好的感知具体发生的检查情况。

### 解析Agent传入的数据实现

目前BoesFS-Agent和BoesFS-in-Kernel**所约定的传递参数的格式和字段含义**，如下表所示：

| 字段    | 类型       | 含义                                                         |
| ------- | ---------- | ------------------------------------------------------------ |
| fd      | 无符号整型 | BoesFS-Agent加载到内核的eBPF字节码的用户态fd指针             |
| pid     | 无符号整型 | 运行起的被沙盒程序的进程pid                                  |
| kill    | 无符号整型 | 是否开启终止异常进程，kill如果为0则不开启，否则开启，并且kill的值为拒绝次数最大值 |
| log     | 布尔类型   | log为0表示不写日志，log为1表示写日志                         |
| logpath | 字符串     | 审计日志文件的文件名                                         |
| elfpath | 字符串     | 不可信程序的程序名                                           |

**mount系统调用及其raw_data参数是BoesFS-Agent和BoesFS交互的桥梁**。文件系统类型（file_system_type）的mount接口原型的参数raw_data，为mount系统调用提供了挂载时向mount接口函数传递数据的方式。BoesFS-Agent向BoesFS-in-Kernel传递数据就是通过raw_data参数完成，以约定格式的字符串形式传递。

**BoesFS的parse模块负责参数解析与合法性检验**。BoesFS读取该数据后，会按照预定的格式，在内核对字符串做匹配解析操作（parse.c），在解析同时会根据字段的类型进行合法性的验证。约定的格式为：①通过"="来指明参数的值，例如"fd=xxx"；②通过","来区分不同的字段，例如"fd=xxx,kill=xxx"。

**解析后的参数存放在每个BoesFS层的超级块中**。根据BoesFS-in-Kernel的结构设计，BoesFS-Agent可以运行多个BoesFS层来同时支持并发对多个不可信进程的沙盒执行。每个BoesFS层存在一份对应的检查规则和定义参数，超级块能够唯一标识每一个BoesFS层，因此BoesFS-in-Kernel会将这些解析后的参数存放于每一个BoesFS层的超级块中。想使用这些参数的时候，当某个文件请求到达BoesFS层，需要通过文件请求的参数（如file、path、dentry或者inode对象）获取所对应的超级块，然后再根据超级块获取附加在其上的参数来使用。

下面展示了BoesFS超级块附加信息的数据结构。

```c
struct boesfs_sb_info {
	struct super_block *lower_sb; // BFS的超级块指针
	struct bpf_prog *prog_pos; // prog的指针
	int pid; // 被沙盒的进程pid
	int kill; // 是否开启终止选项
	int deny; // 拒绝次数
	int log; // 是否开启日志选项
	char logpath[SINGLE_PATH_MAX]; // 日志文件路径
	char elfpath[SINGLE_PATH_MAX]; // 被沙盒的进程名
};
```

实现这解析BoesFS-Agent参数的这部分逻辑的代码主要在Code/BoesFS-in-Kernel/parse.c中实现。

### BoesFS的eBPF支持实现

**第一，介绍BoesFS的动态eBPF prog类型注册和注销**。BoesFS在内核中新增了自定义的eBPF hook点，需要在内核中注册一个新的eBPF字节码类型。在Linux 4.11及其以下的版本，注册新的eBPF字节码类型可以在内核模块中动态的完成，在更高的Linux内核版本上，注册新的eBPF字节码类型只能在修改内核源代码的基础上完成。我们在Linux 4.11上探索和实现了eBPF动态注册的内核模块化实现（具体实现参考eBPF Helper一节）。在内核模块安装（insmod）的时候，会调用eBPF Helper封装好的注册方法进行eBPF新的类型进行注册。在内核模块卸载（rmmod）的时候，也会调用对应的方法进行类型的取消注册。具体参考Code/BoesFS-in-Kernel/main.c中的实现。

```c
//main.c

static int __init init_boesfs_fs(void){
    ...
    err = boesfs_register_prog_type(); // 注册BoesFS prog 类型
    ...
}

static void __exit exit_boesfs_fs(void)
{
    ...
	boesfs_unregister_prog_type(); // 取消注册
	...
}
```

**第二，介绍解析prog fd和运行字节码的实现**。在解析Agent传入数据实现的一部分已经提到，解析后得到了BoesFS-Agent传来的prog fd。prog fd是用户态程序加载安全检查规则字节码后，能够使用的字节码fd。BoesFS内核层根据prog fd需要找到BoesFS-Agent进程fd表中的prog fd所对应的prog结构体的指针（该指针会存放在超级块中），并能够在指定的位置（hook点）运行该prog指针对应的字节码。实现获取和运行字节码的这部分逻辑的代码主要在Code/BoesFS-in-Kernel/prog.c中实现。

**第三，介绍BoesFS挂载时填充超级块的逻辑**。BoesFS层将其对应的参数挂载在其超级块附加信息中。每个mount()函数都要实现一个填充超级块的回调函数，两者传递的参数只有一个指针域，因此定义

6.挂载数据类型、挂载BoesFS时的获取Agent数据、填充超级块的逻辑

```c
// boesfs.h

struct boesfs_mount_data {
	void *dev_name;
	char *agent_info; // Agent data
};
```

```c
// main.c

struct dentry *boesfs_mount(struct file_system_type *fs_type, int flags,
			    const char *dev_name, void *raw_data)
{
	struct boesfs_mount_data mount_data;
	mount_data.dev_name = (void *)dev_name;
	mount_data.prog_info = (char *)raw_data;

	return mount_nodev(fs_type, flags, (void *)mount_data,
			   boesfs_read_super);
}
```

```c
// main.c

static int boesfs_read_super(struct super_block *sb, void *raw_data, int silent)
{
	...
      
	struct boesfs_mount_data * mount_data = (boesfs_mount_data * raw_data);
	char *dev_name = mount_data->dev_name;
	char * prog_info = mount_data->prog_info;
	int prog_fd;
  
	...
      
	/* BoesFS get prog_fd*/
	prog_fd = boesfs_get_prog_fd(prog_info);// 从prog_info得到prog_fd

	if (prog_fd == -1) {
		printk("Error: prog_fd=%d\n", prog_fd);
		goto out;
	}
  
	printk("INFO: prog_fd=%d\n", prog_fd);

	...

	if (boesfs_set_prog_pos(sb, prog_fd))
		printk("Error: Set prog pos failed\n");
    ...
}
```

**第四，介绍BoesFS取消挂载时清空超级块的逻辑**。实现umount释放超级块的逻辑

```c
// main.c

void boesfs_shutdown_super(struct super_block *sb)
{
	bpf_prog_put(BOESFS_SB(sb)->prog_pos); // 释放掉超级块对prog的引用
	return generic_shutdown_super(sb);
}
```

**第五，介绍注册BoesFS文件系统的类型**。

```c
static struct file_system_type boesfs_fs_type = {
	.owner		= THIS_MODULE,
	.name		= BOESFS_NAME,
	.mount		= boesfs_mount, // 我们填充超级块的逻辑
	.kill_sb	= boesfs_shutdown_super, // 我们释放超级块的逻辑
	.fs_flags	= FS_USERNS_MOUNT, // 面向非特权用户
};
```

8.面向非特权挂载

需要修改fs_flags:FS_USERNS_MOUNT

### BoesFS参数采集和传递给eBPF字节码的实现

#### BoesFS hooked VFS operations

目前boesfs拟支持的API（VFS operations）拟包括：

- [x] read
- [x] write
- [x] lookup
- [x] open
- [x] unlink
- [x] mkdir
- [x] rmdir
- [ ] link
- [ ] symlink
- [ ] readlink

- [ ] create
- [ ] mknod
- [ ] rename
- [ ] setattr
- [ ] getattr
- [ ] llseek
- [ ] iterate
- [ ] d_revalidate
- [ ] d_release
- [ ] put_super
- [ ] statfs
- [ ] remount_fs

目前boesfs拟支持的对象包括：

- [x] file
- [x] inode
- [ ] dentry
- [ ] super block

其中，BoesFS导出的API和VFS对象对应关系如下表：

| VFS对象     | BoesFS导出的API                                              |
| ----------- | ------------------------------------------------------------ |
| file        | read、write、open、iterate、llseek、                         |
| inode       | lookup、unlink、mkdir、rmdir、readlink、create、mknod、rename、setattr、getattr、link、symlink、 |
| dentry      | d_revalidate、d_release                                      |
| super block | statfs、remountfs、put_super、remount_fs                     |

注：加粗的表示项目第一阶段试点的hook列表。

BoesFS部分hook的函数及其采集的参数、采集的原因和场景分析，如下表所示：

| 编号 | API函数      | 检查参数个数 | 支持的参数列表                                                                                       | 对应的操作对象 | hook原因描述                                                                                                                                             |
| ---- | ------------ | ------------ | ---------------------------------------------------------------------------------------------------- | -------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 0    | read         | 3            | ①char filename[PATH_MAX]，文件完整路径名。②int len: 读取数据的长度。③int offset: 读取的偏移指针。 | file           | 读取一个文件需要通过read函数。用户可以利用read编写规则，设置文件读取相关的沙盒控制。允许读取的文件的文件名列表，允许读多少数据，允许从哪里开始读等。     |
| 1    | write        | 3            | ①char filename[PATH_MAX]，文件完整路径名。②int len: 读取数据的长度。③int offset: 写入的偏移指针。 | file           | 往一个文件里写需要通过write函数。用户可以利用write编写规则，设置文件写入相关的沙盒控制。允许写入文件的文件名列表，允许写多少数据，允许从哪里开始写等。   |
| 2    | lookup       | 2            | ①char filename[PATH_MAX]，文件完整路径名。②int flags: lookup标志位。                               | inode          | 访问一个文件需要都要通过lookup函数。用户可以利用lookup编写规则，设置文件访问相关的沙盒控制。实现隐私文件对不可信应用的完全隐藏。                         |
| 3    | open         | 1            | ①char filename[PATH_MAX]，文件完整路径名。                                                          | file           | 打开一个文件需要经过open函数。用户可以利用open编写规则，设置文件打开相关的沙盒控制。允许进程打开哪些文件。                                               |
| 4    | mkdir        | 2            | ①char filename[PATH_MAX]，文件完整路径名。②int mode，创建的模式                                    | inode          | 创建一个文件夹需要通过mkdir函数。用户可以利用mkdir编写规则，设置进程允许创建目录相关的沙盒控制。比如允许在哪个位置下创建文件夹，是否允许创建隐藏文件夹。 |
| 5    | unlink       | 1            | ①char filename[PATH_MAX]，文件完整路径名。                                                          | inode          | 删除一个文件需要都要通过unlink函数。用户可以利用unlink编写规则，设置文件删除相关的沙盒控制。实现禁止不可信文件随意删除本机文件。                         |
| 6    | rmdir        | 1            | ①char filename[PATH_MAX]，文件完整路径名。                                                          | inode          | 采集理由同unlink。不同之处在于删除一个文件夹。                                                                                                           |
| 7    | readlink     |              |                                                                                                      |                |                                                                                                                                                          |
| 8    | link         |              |                                                                                                      |                |                                                                                                                                                          |
| 9    | symlink      |              |                                                                                                      |                |                                                                                                                                                          |
| 10   | create       |              |                                                                                                      |                |                                                                                                                                                          |
| 11   | mknod        |              |                                                                                                      |                |                                                                                                                                                          |
| 12   | rename       |              |                                                                                                      |                |                                                                                                                                                          |
| 13   | link         |              |                                                                                                      |                |                                                                                                                                                          |
| 14   | setattr      |              |                                                                                                      |                |                                                                                                                                                          |
| 15   | getattr      |              |                                                                                                      |                |                                                                                                                                                          |
| 16   | llseek       |              |                                                                                                      |                |                                                                                                                                                          |
| 17   | iterate      |              |                                                                                                      |                |                                                                                                                                                          |
| 18   | d_revalidate |              |                                                                                                      |                |                                                                                                                                                          |
| 19   | d_release    |              |                                                                                                      |                |                                                                                                                                                          |
| 20   | put_super    |              |                                                                                                      |                |                                                                                                                                                          |
| 21   | statfs       |              |                                                                                                      |                |                                                                                                                                                          |
| 22   | remount_fs   |              |                                                                                                      |                |                                                                                                                                                          |

详细整理vfs op函数的全部原型...

#### 采集参数的格式定义

待补充

#### 从VFS对象实现绝对路径解析

[Linux内核中从inode结构得到文件路径名 (terenceli.github.io)](https://terenceli.github.io/技术/2014/08/31/get-the-full-pathname-from-inode#第三节)

#### 所有API采集参数的实现

待补充

### Log日志输出实现

[【粉丝问答14】如何在内核中操作某个文件？ - 知乎 (zhihu.com)](https://zhuanlan.zhihu.com/p/359338405)

### 终止恶意进程的实现

### 修改用户资源限制的实现

在挂载内核模块的时候，需要指定

```shell
sudo insmod boesfs.ko user=xxx,xxx limit=xxx,xxx
```

```shell
# /etc/security/limits.conf
boes	hard	memlock		512
boes    soft    memlock     512
```



## **3 eBPF Helper**

- 架构图
  ![](../images/ebpf-helper-k.png)

### **与eBPF prog和Boesfs-Kernel接口**

- **ebpf_helper.h**
  - 对于每一种操作，也即每一种vfs_function，都有自己采集参数的结构体. 对eBPF prog编写者更加友好,避免编写者需要考虑每个位置存放什么参数.
  - struct boesfs_args即为传递给eBPF prog的struct bpf_context;

  ```c
  typedef struct read_boesfs_args{
      int offset;
      int cnt;
      char path[PATH_MAX_SUPP];
  } read_boesfs_args;
  ...
  //  union统一起来. 便于is_valid_access检测内存访问越界.
  typedef union args{
      lookup_boesfs_args lookup_args;
      unlink_boesfs_args unlink_args;
      read_boesfs_args   read_args;
      open_boesfs_args   open_args;
      write_boesfs_args  write_args;
  } union_args;
  //  传递给bpf prog的上下文结构体
  typedef struct boesfs_args{
      boesfs_op_t op;
      union_args	args;
  }boesfs_args;
  ```

### **helper function**

- **ebpf_helper.c**
- 如何新定义eBPF prog type，并且提供eBPF Helper function ?

  - Flexible: 放在beosfs下，进行模块化编译. 将eBPF prog type和eBPF Helper function作为内核模块插入到kernel中.
  - Normal : 放在kernel/fs下，将eBPF prog type 和 eBPF Helper function放入kernel编译.
  - 关于是否可以模块化的讨论在下文.
- **提供helper func**:

  - 提供方式：
    - 对于新定义的helper function，将定义写在ebpf_helper.c中；
    - 对于kernel中已经存在的helper function，通过LKM Supporter获取函数指针即可.
- **bpf_boesfs_read_args** : 根据需求，正确的将union_args拷贝到eBPF prog stack上.

  - 为避免给eBPF prog的编写带来负担：编写者需要知道哪个位置存放什么参数，再一个一个拷贝参数
  - 由上述知已经对每种vfs定义了一种参数结构体. 这里将对应类型的结构体拷贝到eBPF prog的stack上。然后编写者只需要知道结构体类型，就可以引用各个变量。

  ```c
  //  根据type，将上下文src拷贝到bpf prog的栈上(dst)
  BPF_CALL_3(bpf_boesfs_read_args, boesfs_op_t, type , void*, dst , void*, src)
  {
      int ret = -EINVAL;
      int sz = sizeof (union_args);
      void *args = &(((boesfs_args*)src)->args);
      if(type == BOESFS_OPEN || type == BOESFS_READ || type == BOESFS_WRITE){
          ret = probe_kernel_read(dst, args , sizeof(read_boesfs_args));
      } else if(type == BOESFS_LOOKUP) {
          ret = probe_kernel_read(dst, args , sizeof(lookup_boesfs_args));
      } else {
          printk(KERN_INFO "Invalid boesfs_op_t\n");
      }
      if(unlikely(ret < 0)){
          memset(dst,0,sz);
      }
      return ret;
  }
  static const struct bpf_func_proto bpf_boesfs_read_args_proto = {
      .func		= bpf_boesfs_read_args,
      .gpl_only	= true,
      .ret_type	= RET_INTEGER,      //  function returns integer
      .arg1_type	= ARG_ANYTHING,
      .arg2_type	= ARG_PTR_TO_MEM,   //  pointer to valid memory (stack, packet, map value)
      .arg3_type  = ARG_PTR_TO_CTX,   //  pointer to context
  };
  ```
- **bpf_boesfs_acl_dfs_path** : ACL模式中 用于在map中查询path及其父目录的规则.

  - 遵循深度优先原则，由深至浅查询父目录
  - return null : p_map中 无path以及其父目录的 acl规则
  - return value : p_map中 path的最深父目录的 acl规则
  - 如果该思路可行，后续可能可以优化?

  ```c
  BPF_CALL_2(bpf_boesfs_acl_dfs_path, void* ,p_map , void *,path)
  {
      char back[PATH_MAX_SUPP] = {0};
      probe_kernel_read(back, path ,sizeof(path));
      void *t = NULL;
      //  由深到浅，查询权限
      //  查询到结果 或者 到 '/' 后停止查询
      while(back[1] != '\0' && t == NULL)
      {
          t = k_bpf_map_lookup_elem_proto->func(p_map,back,0,0,0);
          skipelem(back);
      }
      return t;
  }
  
  static const struct bpf_func_proto bpf_boesfs_dfs_path_proto = {
      .func		= bpf_boesfs_acl_dfs_path,
      .gpl_only	= true,
      .ret_type	= RET_PTR_TO_MAP_VALUE_OR_NULL,     //  returns a pointer to map elem value or NULL
      .arg1_type  = ARG_CONST_MAP_PTR,                //  const argument used as pointer to bpf_map
      .arg2_type	= ARG_PTR_TO_MAP_KEY,
  };
  ```

### **verifier of boesfs**

- struct **bpf_verifier_ops boesfs_verifier_ops** :

  - 对于每一种eBPF prog类型，都有一个自定义的verifier，自定义的时候至少需要完成以下两种功能
    - get_func_proto ：自定义helper function set 以及 检测参数
    - is_valid_access：自定义部分指令合法性检验（限制对于struct context_bpf的读写）.

    ```c
    const struct bpf_verifier_ops boesfs_verifier_ops = {
        .get_func_proto = beosfs_prog_func_proto,
        //  return eBPF function prototype for verification
        .is_valid_access = beosfs_is_valid_access,
        //  return true if 'size' wide access at offset 'off' within bpf_context * with 'type' (read or write) is allowed
    };
    ```
- **beosfs_prog_func_proto** , 作用如下

  - 自定义helper function set :
    - 当bpf_kern prog经CLANG和LLVM编译成字节码成为bpf_kern.o后，其调用的helper function实际上没有被编译成真正的函数地址，而是一个function id。会在bpf_user进行load_bpf_file时，被core.c中的fixup_bpf_calls()进行修正
    - 依赖于beosfs_prog_func_proto，根据function id 获取正确的helper function
    - core.c : fixup_bpf_calls()

    ```c
    static int fixup_bpf_calls(){
        ...
        //  根据 func id 获取到正确的 bpf_func_proto , 进而获取到正确的 func 地址
            fn = prog->aux->ops->get_func_proto(insn->imm);
            ...
        //  insn->imm修正为BPF_CALL(func)地址 - base地址
            insn->imm = fn->func - __bpf_call_base;
        ...
    }
    ```
  - 检测参数合法：
    - 根据获取到proto，检测eBPF prog调用时使用的参数是否正确
    - kernel/bpf/verifier.c

    ```c
    static int check_call(struct bpf_verifier_env *env, int func_id)
    {
        fn = env->prog->aux->ops->get_func_proto(func_id);
        ...
        /* check args */
        err = check_func_arg(env, BPF_REG_1, fn->arg1_type, &meta);
        if (err)
            return err;
        err = check_func_arg(env, BPF_REG_2, fn->arg2_type, &meta);
        ...
    ```
  - **beosfs_prog_func_proto实现**
    ```c
    static const struct bpf_func_proto *
    beosfs_prog_func_proto(enum bpf_func_id func_id,const struct bpf_prog *prog)
    {
        switch (func_id) {
        case BPF_FUNC_map_lookup_elem:
            return k_bpf_map_lookup_elem_proto;
        // ...
        case BPF_FUNC_boesfs_read_args:
            return &bpf_boesfs_read_args_proto;
        default:
            return NULL;
        }
    }
    ```
- **beosfs_is_valid_access**:

  - verifier of boesfs 限制eBPF prog对于kernel传入的struct bpf_context 的访问行为，防止破坏kernel内存.
    - 只读,对齐
    - 访问范围不超过struct boesfs_args
  - 关于更多的eBPF prog合法性检测相关，**补充在eBPF.md**。
  - 简言之，在verifier检测程序合法性时，如果操作的是**PTR_TO_CTX**类型，那么**verifier通过is_valid_access()进行判断操作是否合法**，若is_valid_access不允许则会拒绝该prog
  - kernel中相关代码见下:/kernel/bpf/verifier.c

  ```c
  /* check access to 'struct bpf_context' fields */
  static int check_ctx_access(struct bpf_verifier_env *env, int off, int size,
                  enum bpf_access_type t, enum bpf_reg_type *reg_type)
  {
      ...
      if (env->prog->aux->ops->is_valid_access &&
          env->prog->aux->ops->is_valid_access(off, size, t, reg_type)) {
          /* remember the offset of last byte accessed in ctx */
          if (env->prog->aux->max_ctx_offset < off + size)
              env->prog->aux->max_ctx_offset = off + size;
          return 0;
      }
      ...
      verbose("invalid bpf_context access off=%d size=%d\n", off, size);
      return -EACCES;
  }
  ```

  - beosfs_is_valid_access实现

  ```c
  static bool boesfs_prog_is_valid_access(int off, int size, enum bpf_access_type type,enum bpf_reg_type *reg_type)
  {
      if (off < 0 || off >= sizeof(boesfs_args))
          return false;
      //  只读
      if (type != BPF_READ)
          return false;
      //  对齐
      if (off % size != 0)
          return false;
      //  bpf prog对于传入的ctx的访问范围不能超过struct boesfs_args
      if (off + size > sizeof(boesfs_args))
          return false;
      return true;
  }
  ```

### **在kernel中注册BPF_PROG_TYPE_BOESFS类型**

#### **思路**

- 4.11.12及以下的kernel版本中，所有 eBPF prog type 以双向链表的形式组织在一起，且链表的头节点为bpf_prog_types。我们先将该链表称之为 eBPF prog list

  ```c
  syscall.c
  static LIST_HEAD(bpf_prog_types);
  ```
- 所以我们的**思路**就是定义一个Boesfs eBPF prog类型的节点，如下，然后将其挂到eBPF prog list。遵循kernel中已有类型的命名风格，我们将该要插入的节点称之为 boesfs_type

  - insmod时将 boesfs_type 挂到链表上。insmod时会调用到我们的boesfs_register_prog_type()
  - rmmod时将 boesfs_type 从链表上摘下来。rmmod时会调用到我们的boesfs_unregister_prog_type()

  ```c
  //  BPF_PROG_TYPE_BOESFS节点
  static struct bpf_prog_type_list boesfs_type = {
      .ops	= &boesfs_prog_ops,
      .type	= BPF_PROG_TYPE_BOESFS,
  };
  ```

#### **版本差异分析**

- 然而关于如何挂载bpf_prog_type_list节点，在4.10及以下 和 4.11中的操作方式是不同的，**关键原因在于 bpf_prog_type_list节点是否是__ro_after_init**。 具体阐述如下。

##### **4.10 实现**

- **在4.10及以下中，bpf_prog_type_list节点 类型均为__read_mostly**，例子如下。

  - __read_mostly语义：将修饰的变量放在.data.read_mostly section中，这样Linux Kernel被加载时，该数据将被存放在Cache中，提高效率。

  ```c
  /net/core/filter.c
  static struct bpf_prog_type_list xdp_type __read_mostly = {
      .ops	= &xdp_ops,
      .type	= BPF_PROG_TYPE_XDP,
  };
  ...
  static int __init register_sk_filter_ops(void)
  {
      ...
      bpf_register_prog_type(&xdp_type);
      ...
      return 0;
  }
  ```
- 也即这个双向链表上的所有**eBPF prog节点的指针是可修改的**，不是read only的；也即我们可以直接利用kernel已有的**list_add和list_del API，对该双向链表进行普通的头插和删除**

  - list_add : 双向链表的头插法
    ```c
    static inline void __list_add(struct list_head *new, struct list_head *prev, struct list_head *next)
    {
        next->prev = new;
        new->next = next;
        new->prev = prev;
        prev->next = new;
    }
    ```
  - list_del : 双向链表的删除节点
    ```c
    static inline void __list_del(struct list_head * prev, struct list_head * next)
    {
        next->prev = prev;
        WRITE_ONCE(prev->next, next);
    }
    ```
- 综上分析，我们插入和删除 boesfs_type 的代码如下

  - **插入** : k_bpf_register_prog_type 会调用到 list_add
    ```c
    int __init boesfs_register_prog_type(void)
    {
        k_bpf_register_prog_type(&boesfs_type);   
    }
    ```
  - **移除** : 从双向链表上摘下 boesfs_type
    ```c
    int __exit boesfs_unregister_prog_type(void)
    {
        list_del(&(boesfs_type.list_node));
    }
    ```
- 最后，我们得到的eBPF prog list如图
  ![](../images/bpf_prog_list-4.10.png)

#### **4.11 实现**

- **在4.11中，bpf_prog_type_list节点 类型均为__ro_after_init**，例子如下

  - __ro_after_init语义：kernel在初始化过程中会写入一些内容，但在**初始化之后这部分内容确定为只读**。

  ```c
  /net/core/filter.c
  static struct bpf_prog_type_list xdp_type __ro_after_init = {
      .ops	= &xdp_ops,
      .type	= BPF_PROG_TYPE_XDP,
  };
  static int __init register_sk_filter_ops(void)
  {
      ...
      bpf_register_prog_type(&xdp_type);
      ...
      return 0;
  }
  ```
- 故**由于__ro_after_init**，当我们想把 boesfs_type 挂到链表上时，我们不可以对这个双向链表上的已经存在的节点做出修改，也即我们不可改变已存在节点的prev pointer，倘若对其进行操作会触发unable to handle kernel paging request at [0xaddr]的kernel bug。所以我们不能正常的进行双向链表的操作。综上，我们实现的插入和删除操作如下:

  - 插入时 只改变 要插入的节点 以及 头节点的指向
  - 删除时 只改变 前方节点 的指针的指向。
  - **头插**

  ```c
  int __init boesfs_register_prog_type(void) 
  {
      //  头插法
      struct list_head *new = &(boesfs_type.list_node);
      // on Linux 4.11
      new->next = k_bpf_prog_head->next;
      new->prev = k_bpf_prog_head;
      k_bpf_prog_head->next = new;
      return 0;
  }
  ```

  - **移除**

  ```c
  int __exit boesfs_unregister_prog_type(void)
  {
      struct list_head *del = &(boesfs_type.list_node);
      struct list_head *prev = del->prev;
      WRITE_ONCE(prev->next,del->next);
      del->next = LIST_POISON1;
      del->prev = LIST_POISON2;
      return 0;
  }
  ```
- 最后，我们得到的eBPF prog list如图
  ![](../images/bpf_prog_list-4.11.png)
- **正确性：**
- **4.10** 版本中的 做法 正确性显然。
- **4.11** 版本中的 做法 依旧正确，讨论如下：在我们插入之后，该双向链表结构如上图，描述如下

  - 从头节点向后正序遍历该链表，可以遍历到所有的eBPF prog节点（包括我们新插入的boesfs_type）
  - 从任意节点向前倒序遍历该链表，可以遍历到所有kernel中原本就有的eBPF prog节点，但不会遍历到我们新插入的boesfs_type
  - 在我们插入之后，仍可以再次头插（当然，用户也应该基本没这个需求再去插入eBPF prog节点）；
  - 在我们插入之后，新插入的boesfs_type节点 以及 原本就存在的节点 仍然可以正常摘下。
  - 然后kernel使用eBPF prog list，都是通过macro list_for_each_entry，从头节点bpf_prog_types开始向后遍历的来寻找eBPF prog节点的，**故我们的操作是正确的**。如下是kernel使用eBPF prog list的例子
  - eBPF prog list何时在kernel中起作用：在用户态调用bpf syscall加载字节码时，最终会调用到kernel的syscall.c中的bpf_prog_load函数，该函数中会通过遍历list，来判断kernel是否支持该类型的eBPF progs：支持则获取其verifier；不支持则返回失败。代码见下
    ```c
    syscall.c
    static int bpf_prog_load(union bpf_attr *attr)
    {
        enum bpf_prog_type type = attr->prog_type;
        struct bpf_prog *prog;
        ...
        err = find_prog_type(type, prog);
        if (err < 0)
            goto free_prog;
        ...
    }
    
    static int find_prog_type(enum bpf_prog_type type, struct bpf_prog *prog)
    {
        struct bpf_prog_type_list *tl;
    
        list_for_each_entry(tl, &bpf_prog_types, list_node) {
            if (tl->type == type) {
                prog->aux->ops = tl->ops;
                prog->type = type;
                return 0;
            }
        }
    
        return -EINVAL;
    }
    ```

### **关于是否可以模块化eBPF helper**

- **关于eBPF helper 是否可以作为内核模块插入**

  - 4.11及以下可以，之上不行
  - 经验证，4.11版本内核的可以将bpf.c作为模块化进行编译，且可以正确的注册新的程序类型，并且被bpf prog调用到helper func，然而高版本(>4.11)不行。原因如下
    - 高版本内核不再支持bpf_prog_type_list，而是一开始就静态写死成一个数组，导致不能通过bpf_register_prog_type (list_add)来向kernel注册新的bpf程序类型
    - 都是因为这个[patch](https://www.mail-archive.com/netdev@vger.kernel.org/msg162502.html)
    - 所以目前如果要在5.x版本注册新的bpf prog type，则必须将boesfs的bpf相关全部放入kernel，无法模块化插入。
  - linux kernel code : 4.1x. syscall.c

  ```c
  //  syscall.c
  void bpf_register_prog_type(struct bpf_prog_type_list *tl)
  {
      list_add(&tl->list_node, &bpf_prog_types);
  }
  //  bpf_trace.c
  //  各个类型的prog通过该func注册自己的bpf_prog_types,如
  static int __init register_kprobe_prog_ops(void)
  {
      bpf_register_prog_type(&kprobe_tl);
      bpf_register_prog_type(&tracepoint_tl);
      bpf_register_prog_type(&perf_event_tl);
      return 0;
  }
  ```

  - linux kernel code : > 4.11. linux bpf_types.h. 注册方式改变，变成写死的静态数组

  ```c
  BPF_PROG_TYPE(BPF_PROG_TYPE_SOCKET_FILTER, sk_filter_prog_ops)
  BPF_PROG_TYPE(BPF_PROG_TYPE_SCHED_CLS, tc_cls_act_prog_ops)
  BPF_PROG_TYPE(BPF_PROG_TYPE_SCHED_ACT, tc_cls_act_prog_ops)
  BPF_PROG_TYPE(BPF_PROG_TYPE_XDP, xdp_prog_ops)
  BPF_PROG_TYPE(BPF_PROG_TYPE_CGROUP_SKB, cg_skb_prog_ops)
  //  sycall.c
  static const struct bpf_verifier_ops * const            bpf_prog_types[] = {
  #define BPF_PROG_TYPE(_id, _ops) \
      [_id] = &_ops,
  #define BPF_MAP_TYPE(_id, _ops)
  #include <linux/bpf_types.h>
  #undef BPF_PROG_TYPE
  #undef BPF_MAP_TYPE
  };
  ```

### 表格

一些字节码可能会用到helper function列表

| 编号 | API函数                                                                                     | 作用                                                                                                                                                                                                                           | 参数                                                     | 返回值                                      | 场景                                                                                                         |  |  |  |  |
| ---- | ------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------------------------------------- | ------------------------------------------- | ------------------------------------------------------------------------------------------------------------ | - | - | - | - |
| 1    | int bpf_boesfs_read_args(boesfs_op_t type , void *dst , void *src)                          | 根据type，从ctx中拷贝上下文到eBPF prog stack                                                                                                                                                                                   | type是操作类型，dst是eBPF prog stack上的缓冲区，src是ctx | success return 0                            | eBPF prog需要将ctx中的信息作为map操作的key                                                                   |  |  |  |  |
| 2    | u64 bpf_get_current_pid_tgid(void)                                                          | 获取pid和tgid                                                                                                                                                                                                                  |                                                          | current_task->tgid << 32\|current_task->pid | eBPF prog 统计是哪个process尝试进行非法操作                                                                  |  |  |  |  |
| 3    | long bpf_get_current_comm(void *buf, u32 size_of_buf)                                       | 获取当前进程的进程名                                                                                                                                                                                                           | buf缓冲区                                                | 当前进程名存在buf中. success : return 0     | eBPF prog统计是哪个process尝试进行非法操作                                                                   |  |  |  |  |
| 4    | long bpf_trace_printk(const char *fmt, u32 fmt_size, ...)                                   | 打印字符串到/sys/kernel/debug/tracing/trace                                                                                                                                                                                    |                                                          | 写入字节数                                  | 性能低，应当仅用于debug                                                                                      |  |  |  |  |
| 5    | void *bpf_map_lookup_elem(struct bpf_map *map, const void *key)                             | 在map中读取k-v                                                                                                                                                                                                                 |                                                          | found : value / not found : NULL            | eBPF prog 查询path是否在控制访问列表中                                                                       |  |  |  |  |
| 6    | long bpf_map_update_elem(struct bpf_map *map, const void *key,const void *value, u64 flags) | 依据flags,将map中key对应得v更新为value                                                                                                                                                                                         |                                                          | success: 0                                  | eBPF prog统计非法操作次数                                                                                    |  |  |  |  |
| 7    | long bpf_map_delete_elem(struct bpf_map *map, const void *key)                              | map中删除key                                                                                                                                                                                                                   |                                                          | success: 0                                  | eBPF prog删除规则/删除访问记录                                                                               |  |  |  |  |
| 8    | long bpf_probe_read(void *dst, u32 size, const void *unsafe_ptr)                            | 从kernel的unsafe_ptr拷贝到dst                                                                                                                                                                                                  |                                                          | success: 0                                  | 如果用户不想使用BOESFS提供的read_args helper func，想自己单独拷贝某个ctx中的成员，可以使用该函数             |  |  |  |  |
| 9    | long bpf_probe_read_str(void *dst, u32 size, const void *unsafe_ptr)                        | 从kernel的unsafe_ptr拷贝str到dst                                                                                                                                                                                               |                                                          | success: 0                                  | 如果用户不想使用BOESFS提供的read_args helper func，想自己单独拷贝某个ctx中的字符串成员，可以使用该函数       |  |  |  |  |
| 10   | u64 bpf_ktime_get_ns(void)                                                                  | 获取时间                                                                                                                                                                                                                       |                                                          | Current ktime                               | eBPF prog 统计发生非法操作时间                                                                               |  |  |  |  |
| 11   | long bpf_perf_event_output(void *ctx, struct bpf_map *map, u64 flags, void *data, u64 size) | 与BPF_MAP_TYPE_PERF_EVENT_ARRAY类型的map以及poll配合使用，实现user态程序监听字节码程序中的map。（在高版本的libbpf中有较好的封装，然而4.11没有；使用方法详细可见trace_output_user/kern.c，关于该函数的详细介绍可以看linux文档） | ctx易知; map类型为BPF_MAP_TYPE_PERF_EVENT_ARRAY类型      | success: 0                                  | 用户态程序需要poll监听字节码程序阻拦了哪些进程 / 哪些违规操作(字节码通过bpf_perf_event_output告知user态程序) |  |  |  |  |
| 12   | u64 bpf_tail_call(u64 ctx, u64 r2, u64 index, u64 r4, u64 r5)                               | 进行尾调用，调用另外一个 eBPF 程序                                                                                                                                                                                             |                                                          | success: 0                                  | 可能有用，但还未知.                                                                                          |  |  |  |  |

## 4 LKM Supporter

![LKM-Supporter](../images/BoesFS-in-Kernel/LKM-Supporter.png)

出于设计理念（参考架构设计），BeosFS项目希望将BoesFS in Kernel以内核模块的方式实现以支持动态的插入内核，而不是在编译内核的时候静态的编入内核中。BeosFS in Kernel除了BoesFS文件系统以外，还结合了eBPF Helper模块。很不幸的是，这个思路面临一些技术挑战。

①eBPF Helper模块（eBPF帮助函数集、BoesFS的eBPF prog类型注册等）无法在内核进行多次注册。内核仅提供了注册eBPF prog类型的API，但并没有提供注销eBPF prog类型的API。

②内核模块和静态编译到内核不同，内核模块只能受限的使用内核中的变量和函数，即导出符号。对于非导出的符号，内核模块无法直接使用。

以尝试将sandfs模块化编译为例，如果没有LKM Supporter的支持，将会面临如下的问题：

![no-LKM-Supporter](../images/BoesFS-in-Kernel/no-LKM-Supporter.jpg)

### 获取内核符号地址的支持

#### 内核符号和内核符号表

内核符号是Linux内核（包括动态插入的内核模块）中定义的变量或者函数名的总称。内核符号表维护了全部内核符号的：①位于内核中的线性地址、②符号类型、③符号名称、④符号所属的内核模块。因此内核符号表通常的格式如下表所示。内核符号表通常位于于 `System.map-$(uname-r)`和 `/proc/kallsyms`两个文件中。前一个文件在内核编译时静态产生，固定不变。后一个文件在内核运行时动态更新。

| 线性地址         | 符号类型 | 符号名称       | 所属模块 |
| ---------------- | -------- | -------------- | -------- |
| ffffffffc07c165c | t        | cleanup_module | [sample] |
| ...              | ...      | ...            | ...      |

#### 导出符号和非导出符号

Linux内核2.6之后，引入了导出符号机制。再不是全部的内核符号都可以直接被内核模块调用了，只有通过EXPORT_SYMBOL或 EXPORT_SYMBOL_GPL导出的符号才能被内核模块直接调用。

因此内核模块是受限的使用内核中的函数，不是所有的内核函数都能被内核模块使用，这和直接静态编译在内核中的模块一个很大的区别。这也是BoesFS项目要直接面对的一个问题。

#### 常用获取内核符号地址的方式

如果想使用某个内核符号，需要获取其对应的地址/指针。通过调研，常被用于获取内核符号地址的方式有以下4种：

①root权限读取/boot/System.map-$(uname-r)文件

②root权限读取/proc/kallsyms文件

③使用内核函数kallsyms_lookup_name()/kallsyms_on_each_symbol()方式

④使用kprobe的方式注册探点方式

值得注意的是，Linux内核5.7版本以后，内核函数kallsyms_lookup_name()/kallsyms_on_each_symbol()不再支持导出。

#### BoesFS LKM Supporter实现

**基本思想**

综合考虑BoesFS运行环境和以上常用4种获取内核符号地址的方式，BoesFS LKM Supporter最终采用kprobe + kallsyms_lookup_name()结合的方式来获取任意内核符号的地址。

##### 具体实现

LKM Supporter主要在supporter.c和supporter.h两个文件中进行实现。

**第一，定义好需要获取的内核符号的函数指针，添加上述函数指针的声明并extern导出**。这个指针将用于承接内核符号的地址。

定义内核符号指针的时候，如果存在某个内核头文件，声明了该内核符号的原型，直接include这个头文件，并使用typeof的方式即可。否则需要查阅对应的内核源码，获取对应内核符号的原型或类型来定义。

```c
// supporter.h
typedef const struct bpf_func_proto * bpf_ktime_get_ns_proto_t; // 变量型
typedef void (*perf_event_output_t)(struct perf_event *event, struct perf_sample_data *data,struct pt_regs *regs); // 函数型
#include <linux/bpf.h>
typedef typeof(bpf_get_trace_printk_proto) * bpf_get_trace_printk_proto_t; // 存在原型型
...
```

```c
// suppoter.c
bpf_ktime_get_ns_proto_t k_bpf_ktime_get_ns_proto = NULL;
perf_event_output_t k_perf_event_output = NULL;
bpf_get_trace_printk_proto_t k_bpf_get_trace_printk_proto = NULL;
...
```

```c
// supporter.h
extern bpf_ktime_get_ns_proto_t k_bpf_ktime_get_ns_proto;
extern bpf_get_trace_printk_proto_t k_bpf_get_trace_printk_proto;
extern perf_event_output_t k_perf_event_output;
```

**第二，使用kprobe的方式封装获取内核符号kallsyms_lookup_name的地址。**

```c
// suppoter.c

#include <linux/kallsyms.h>
#include <linux/kprobes.h> /* kprobe */
#include "supporter.h"

static struct kprobe kp; // 声明一个kprobe 结构体
typedef unsigned long (*kallsyms_lookup_name_t)(const char *name);

static kallsyms_lookup_name_t k_kallsyms_lookup_name = NULL;
unsigned long my_kallsyms_lookup(const char *name){
    if(k_kallsyms_lookup_name == NULL){ // 如果直接获取失败，则用kprobe方式
        kp.symbol_name = "kallsyms_lookup_name"; // 传入内核符号名
        if(!register_kprobe(&kp)){ // 如果返回0，注册成功
            k_kallsyms_lookup_name = (kallsyms_lookup_name_t)kp.addr; // 获取kallsmy_lookup_name函数地址
            unregister_kprobe(&kp); // 取消探测点
        }
    }
    // 调用orig_kallsyms_lookup_name
    return k_kallsyms_lookup_name ? k_kallsyms_lookup_name(name) : 0;
}
```

**第三，使用封装好的kallsyms_lookup_name函数获取所需全部内核符号地址。**

```c
// suppoter.c
void get_all_symbol_addr(void){
    k_bpf_ktime_get_ns_proto = (bpf_ktime_get_ns_proto_t)my_kallsyms_lookup("bpf_ktime_get_ns_proto");
    k_bpf_get_trace_printk_proto = (bpf_get_trace_printk_proto_t)my_kallsyms_lookup("bpf_get_trace_printk_proto");
	k_perf_event_output = (perf_event_output_t)my_kallsyms_lookup("perf_event_output");
    ...
}
```

**第四，和BeosFS和eBPF Helper对接，提供对应内核符号支持。**

BoesFS在初始化内核模块的时候，调用LKM Supporter提供的帮助方法。

```c
// main.c

#include "supporter.h"

static int __init init_boesfs_fs(void)
{
    ...
    get_all_symbol_addr();
    ...
}
```

在eBPF Helper中使用LKM Supporter提供的内核符号。

```c
// bpf.c

#include "supporter.h"

static
const struct bpf_func_proto *sandfs_prog_func_proto(enum bpf_func_id func_id)
{
	switch (func_id) {
	case BPF_FUNC_ktime_get_ns:
		return k_bpf_ktime_get_ns_proto;
    ...
    }
}
```

修改Makefile

```makefile
# Makefile
obj-m += sandfs.o
sandfs-objs := dentry.o file.o inode.o supporter.o bpf.o main.o super.o lookup.o mmap.o
...
# 注意链接顺序
```

### eBPF Helper模块化实现的支持

取消注册eBPF prog类型。内核原来只有注册eBPF 类型的函数。没有取消注册eBPF 类型的函数。

## 5 附录

### BoesFS相关的VFS operations原型和调用分析

#### file_operations

待补充：llseek、interate

**read**

**原型：**

```c
ssize_t read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
```

**参数：**

| 参数  | 解释                                                   |
| ----- | ------------------------------------------------------ |
| filp  | 待读取的文件对象                                       |
| buf   | 用户态指针，要读取到的地方。如果是内核态的指针会报错。 |
| count | 读取数据长度                                           |
| pos   | 读取偏移指针，从哪里开始读                             |

**作用：**读取指定文件的内容到用户空间的内存区域。

**相关调用链：**read/pread64系统调用 -> vfs_read -> read

**write**

**原型：**

```c
ssize_t write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
```

**参数：**

| 参数  | 解释                                                   |
| ----- | ------------------------------------------------------ |
| filp  | 待读取的文件对象                                       |
| buf   | 用户态指针，要读取到的地方。如果是内核态的指针会报错。 |
| count | 读取数据长度                                           |
| pos   | 读取偏移指针，从哪里开始读                             |

**作用：**将用户空间的内存区域的指定内容写入到指定文件。

**相关调用链：**write/pwrite64系统调用 -> vfs_write -> write

**open**

**原型：**

```c
int open(struct inode *inode, struct file *file)
```

**参数：**

| 参数  | 解释                               |
| ----- | ---------------------------------- |
| inode | 想打开文件的路径对应的inode        |
| file  | 为想打开文件创建的一个空的file对象 |

**作用：**在Linux内核源码中，到此步，文件打开（file和inode的绑定）已经完成。因此这个函数只是做异常处理，没有打开文件的作用。参考下面的generic_file_open。

**相关调用链：**open/openat系统调用 -> do_sys_open -> do_filp_open -> path_openat -> do_o_path -> vfs_open -> do_dentry_open -> open

Linux打开一个文件的流程，打开一个文件就是：创建一个path对应的file对象，并将path对应的inode和file绑定，并得到file的文件描述符fd即可。do_sys_open已经获取了当前进程最小的文件描述符fd。do_filp_open根据文件路径名和文件描述符得到nameidata。do_o_path获取nameidata对应的文件路径名对应的path对象。vfs_open得到path对象对应的inode对象。do_dentry_open创建一个新的file对象，并绑定inode，设置mode等。其实到open这步，文件已经打开完成了，inode和file已经被绑定，通常open是用来判断异常，直接return 0或-1。例如下面是通用的open实现：

```c
int generic_file_open(struct inode * inode, struct file * filp)
{
	if (!(filp->f_flags & O_LARGEFILE) && i_size_read(inode) > MAX_NON_LFS)
		return -EOVERFLOW;
	return 0;
}
```

#### inode_operations

待补充：link、**unlink**、symlink、**mkdir**、**rmdir**、readlink、create、mknod、rename、setaddr、getaddr

**lookup**

**原型：**

```c
struct dentry *lookup(struct inode *dir, struct dentry *dentry, unsigned int flags)
```

**参数：**

| 参数   | 解释                                     |
| ------ | ---------------------------------------- |
| dir    | 想要在哪个父目录查询                     |
| dentry | 想要查询的条目dentry（带有文件的文件名） |
| flags  | 查询时传入的标志（可能用来处理异常）     |

**作用：**用于在目录下查询一个inode。根据传入dentry的文件名d_name，在父目录下找到对应的inode。如果找到绑定到dentry。如果没找到就插入NULL。只有目录类型的inode才有此方法。

**相关调用链：**vfs_path_lookup -> filename_lookup -> path_lookupat -> link_path_walk -> walk_component -> lookup_slow -> lookup

其中vfs_path_lookup的原型解释如下：

```c
int vfs_path_lookup(struct dentry *dentry, struct vfsmount *mnt,
		    const char *name, unsigned int flags,
		    struct path *path)
```

| 参数   | 解释                                 |
| ------ | ------------------------------------ |
| dentry | 想要在哪个父目录查询                 |
| mnt    | 父目录所处的挂载点                   |
| name   | 查询时传入的标志（可能用来处理异常） |
| flags  | 查询的标志                           |
| path   | 待填充的path结构体，返回结果         |

**函数作用是**：根据filename，<parent_dentry，mnt>（也就是parent的path对象）来在父目录下，查找filename对应的path对象，可以验证filename对应的dentry的有效性。

相关的重要结构体如下：

```c
struct vfsmount {
	struct dentry *mnt_root;	// 挂载点根目录
	struct super_block *mnt_sb;	// 指向超级块的指针
	int mnt_flags;
}; // 挂载结构 <root_dentry, sb>

struct path {
	struct vfsmount *mnt; // 路径对应的挂载点
	struct dentry *dentry; // path对应的dentry
}; // 路径结构 <mnt, dentry>
```

[(39条消息) 深入linux内核架构--虚拟文件系统VFS(mount及lookup)_vfsmount_土豆西瓜大芝麻的博客-CSDN博客](https://blog.csdn.net/jinking01/article/details/104813672/)

ext2中的ext2_looup()示例：

```c
static struct dentry *ext2_lookup(struct inode * dir, struct dentry *dentry, unsigned int flags)
{
	struct inode * inode;
	ino_t ino;
    // 注：这里就没用到传入的flags

	if (dentry->d_name.len > EXT2_NAME_LEN)
		return ERR_PTR(-ENAMETOOLONG);

	ino = ext2_inode_by_name(dir, &dentry->d_name); // 根据dentry->dname，在父目录dir查找inode对应的inode号
	inode = NULL;
	if (ino) {
		inode = ext2_iget(dir->i_sb, ino); // 在超级块下找到inode号对应的inode
		if (inode == ERR_PTR(-ESTALE)) {
			ext2_error(dir->i_sb, __func__,
					"deleted inode referenced: %lu",
					(unsigned long) ino);
			return ERR_PTR(-EIO); // 找不到返回错误指针
		}
	}
	return d_splice_alias(inode, dentry); // 否则将dentry和inode绑定并返回
}
```

**unlink**

**原型：**

```c
int unlink(struct inode *dir, struct dentry *dentry)
```

**参数：**

| 参数   | 解释                 |
| ------ | -------------------- |
| dir    | 想要在哪个父目录删除 |
| dentry | 想要删除的条目       |

**作用：**在某个父目录的inode下删除某个条目dentry

**相关调用链：**unlink/unlinkat系统调用 -> do_unlinkat -> vfs_unlink -> unlink

**mkdir**

**原型：**

```c
int mkdir(struct inode *dir, struct dentry *dentry, umode_t mode)
```

**参数：**

| 参数   | 解释                           |
| ------ | ------------------------------ |
| dir    | 想要在哪个父目录创建           |
| dentry | 想要创建的目录条目（带有名称） |
| mode   | 创建的模式                     |

**作用：**创建目录条目dentry对应的inode并绑定，同时将dentry添加到父目录inode中

**相关调用链：**mkdir/mkdirat系统调用 -> vfs_mkdir -> mkdir

**rmdir**

**原型：**

```c
int boesfs_rmdir(struct inode *dir, struct dentry *dentry)
```

**参数：**

| 参数   | 解释                 |
| ------ | -------------------- |
| dir    | 想要在哪个父目录删除 |
| dentry | 想要删除的目录条目   |

**作用：**和unlink基本一致，在某个父目录的inode下删除某个目录条目dentry，只是多了dentry是不是目录的判断

**相关调用链：**unlinkat/rmdir系统调用 -> do_rmdir -> vfs_rmdir -> rmdir

#### dentry_operations

待补充：d_revalidate、d_release

#### super_operations

待补充：statfs、remountfs、put_super、remount_fs、iterate

## 6 参考链接

[(40条消息) 浅谈linux - 模块传参_linux中param_arry_不只会拍照的程序猿的博客-CSDN博客](https://blog.csdn.net/rt201314/article/details/116470993)

[Linux驱动之模块参数——学习笔记（6） (dgrt.cn)](https://www.dgrt.cn/a/2575857.html?action=onClick)
