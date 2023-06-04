# 项目遇到的困难

## 困难列表

- [x] 困难1：编译Sandfs的整个项目
- [x] 困难2：sandfs 内核模块化问题
- [x] 困难3：不同版本的Linux eBPF机制有了较大变化
- [x] 困难4：memlock的限制和eBPF Map大小
- [x] 困难5：eBPF的栈访问失败
- [x] 困难6：内核写文件的的写阻塞问题
- [x] 困难7：eBPF Map Update失效
- [x] 困难8：nobody无法创建文件
- [x] 困难9：性能测试时大批量文件读写遇到crash问题
- [ ] 困难10：性能测试时遇到内存耗尽的问题
- [ ] 困难11：性能测试时遇到性能测试时遇到读写失败和性能下降的问题

## 困难1：编译Sandfs的整个项目

3.28-4.2，使用20.04编译SandFS-Kernel，遇到gcc版本、i386和x86-64冲突，需要打patch等问题，到4.2日13点基本解决

4.2日13点发现make完后无法install错误，发现需要在/lib/modules/目录下需要存在4.10.0-rc8+目录，由于对Linux内核版本的不了解，寻找了好久对应的头文件，最后更换了16.04虚拟机升级内核版本，耗时约一天，

4.3日20点完全解决16.04的编译安装问题，编译安装完内核，但发现LibSandFS无法编译，重启虚拟机发现无法启动，推测为内核编译出现问题，晚上新建了虚拟机，4.4日忽略SandFS的说明文档，参考其他内核编译文档约17点编译成功

编译内核成功后编译LibSandFS失败，报错提示‘BPF_PROG_DETACH’ undeclared，原因是因为编译时内核头文件未安装，于4.6晚上编译成功

## 困难2：sandfs 内核模块化问题

### 内核符号丢失问题

在模块化编译sandfs的时候，出现了大量的ebpf helper function proto undeclared的问题，原因是内核符号获取失败，后来采用kprobe探测的方式，若获取符号地址失败，则注册相应的kprobe，再获取kallsmy_lookup_name函数地址，从而得到对应的内核符号地址

### bpf prog ops注册失败问题

由于需要模块化编译sandfs，因此在编译内核时并未注册BPF_PROG_TYPE_SANDFS的helper function获取协议和验证函数，因此在装载sandfs模块时必须先注册相应的内容。而内核中本身只提供了用于注册的函数，而没有取消注册的函数，同时由于自己定义的bpf_prog_type_list sandfs_tl使用了初始化后只读机制使其不能取消注册，造成了装载模块时能注册而卸载模块时无法取消注册的情况。而helper function获取协议和验证函数无法在同一个类型上重复注册，因此导致了sandfs模块只能装入一次的问题。最后通过取消sandfs_tl的初始化后只读机制，并通过内核的链表操作函数编写了一个取消注册的函数在卸载模块的函数中调用成功解决问题。

## 困难3：不同版本的Linux eBPF机制有了较大变化

eBPF在Linux内核源码的更新迭代很快，不同版本的部分实现机制有较大差别。以bpf相关的一个文件syscall.c为例，从4.10.17只有1000行左右，到最新的6.2.11已经到了5325行。大体的机制不变，但增加了很多和项目无关的一些机制。此外，Linux eBPF以4.12版本为分界线，往下的支持eBPF prog types list结构，支持动态注册，往上则不再支持，只能在编译内核的时候写死在内核。

高版本的Linux内核将带来很高难度的开发门槛（无关代码太多），和很不友好的开发环境（每修改一点eBPF相关内容就得完全重新编译内核，至少要3h），但我们又希望项目能尽可能面向高版本内核。

于是我们根据以Linux 4.12版本为分水岭，将项目划分为Flexible和Normal版本。Flexible版本是我们理想中的BoesFS项目，也是我们的开发环境，但它的架构只适用于Linux 4.12版本以下，因此我们的开发环境也将是Linux 4.12以下。Normal版本则是Flexible版基础上的移植，这个设计架构能够用于任何版本的Linux内核。

<待补充>4.11的ro_after_init

然而关于如何挂载eBPF prog type节点(该类型在kernel中叫做struct bpf_prog_type_list，下文中该类型对象简称为“节点”），在4.10及以下 和 4.11中的操作方式是不同的，关键原因在于节点是否是__ro_after_init。
首先明确__ro_after_init语义：被其修饰的变量仅在__init time被初始化一次，之后该变量read only，若对其修改则会触发unable to handle kernel paging request at [0xaddr]的kernel bug。
在4.10中，节点为__read_mostly；然而到4.11之后，节点变为__ro_after_init。故4.11中，eBPF prog types list上已有的节点不可被修改，也即我们不能改变已有节点的指针成员的指向。

所以4.10中，我们可以正常的对该双向链表eBPF prog types list进行头插和移除节点，如图（通过list_add()插入，通过list_del()移除节点）
![](../images/bpf_prog_list-4.10.png)

而在4.11中，我们头插和移除节点时，注意不能改变kernel中原有eBPF prog节点的指针指向。所以我们头插时，头节点和新节点互相指向对方，旧节点的prev仍然指向头节点，新节点的next指针指向原先头节点的的next节点。如图
![](../images/bpf_prog_list-4.11.png)
4.11中，我们这样操作后（即便之后又头插了一些新的eBPF prog type节点），kernel通过头节点向后遍历eBPF prog list能够成功找到新节点以及所有原有的eBPF prog type；如果从后向前遍历该链表，则只是不能找到我们新插入的节点，kernel原有的eBPF prog type仍然能够正常获取。而kernel中对于该链表的使用地方不多，且都是通过macro list_for_each_entry正序遍历该链表（见syscall.c），故我们这样修改是正确的。

关于更详细的4.10和4.11的中分别如何注册和卸载eBPF prog type，请见Boesfs-in-Kernel开发文档。

## 困难4：memlock的限制和eBPF Map大小

## 困难5：eBPF的栈访问失败

加载eBPF字节码时，爆出bpf_load_program() err=13，invalid indirect read from stack off - 264 + 0 size 256。由上下文指令可知这是在访问path时出错.
由[eBPF verifier](https://kernel.org/doc/html//v6.2/bpf/verifier.html)可知
如果一个寄存器从来没被写过，那么他不可读。故我们需要在定义采集参数结构体时对path等成员进行初始化

当然，我们遇到的与eBPF字节码加载的bug还有很多。
比如尝试直接将ctx的成员用于map的查询等操作，爆出type=inv expected=fp的错误，原因在于bpf map helper function的key类型应当为指向ebpf stack的指针
比如尝试在字节码实现参数的拷贝，由于涉及到loop，导致爆出 back-edge from insn xx to xx 的错误，故将拷贝逻辑转移至helper function实现。
又比如尝试对ctx进行写操作，也不会通过verifier的is_valid_access的检测
等等等

## 困难6：内核写文件的的写阻塞问题

## 困难7：eBPF Map Update失效

## 困难8：nobody无法创建文件



## 困难9：性能测试时大批量文件读写遇到crash问题

问题：strlen非法访问导致内核crash

![](../images/遇到的困难/strlen1.png)

![](../images/遇到的困难/strlen2.png)

原因：kernel的get_path模块实现有问题，对Linux内核函数和内存分配机制不熟悉，提前释放了内存，导致内核内存非法访问。



## 困难10：性能测试时遇到内存耗尽的问题

问题：多次运行filebench的时，会出现内存耗尽的问题

![](../images/遇到的困难/memout.png)

下面是具体分析，以跑filebench为例。

最初始的环境下，使用free命令，可以得到空闲内存大小为1227464B。

![](../images/遇到的困难/free0.png)

第一次运行`filebench -f fileserver.f`，运行过程中，使用free命令，可以得到空闲内存大小为85780B。

![](../images/遇到的困难/free1.png)

运行结束后，使用free命令，可以得到空闲内存大小为577568B。

![](../images/遇到的困难/free2.png)

如果不删除prealloc生成的tmp文件目录树，以后每次运行，空闲内存都是类似如上变化，不限次数。

如果删除tmp目录，重新prealloc，那么该测试后，查看空闲内存为586800B。

![](../images/遇到的困难/free3.png)

再次运行该测试，就会出现内存耗尽的失败，如下所示。

![](../images/遇到的困难/memout2.png)

执行系统命令都会失败，如下图所示。

![](../images/遇到的困难/memout3.png)

查看空闲内存可以发现，内存已经近乎用尽，为79336B。

![](../images/遇到的困难/free4.png)

如果不使用BoesFS环境，或者不删除和重新生成tmp目录，则不会遇到这种情况。

原因：**待查找**。目前可以看到的是cache变多了。目前感觉像是使用了BoesFS之后，文件的删除操作没有完全删除彻底？或者是使用了BoesFS之后，文件的创建操作（prealloc）,会让buff/cache增大。



下面给出native环境下的对比结果，不会出现以上的问题：

运行前：

![](../images/遇到的困难/_native0.png)

第一次运行

![](../images/遇到的困难/_native_1.png)

![](../images/遇到的困难/_native1.png)

第二次运行

![](../images/遇到的困难/_native_2.png)

![](../images/遇到的困难/_native2.png)

第三次运行

![](../images/遇到的困难/_native_3.png)

![](../images/遇到的困难/_native3.png)



## 困难11：性能测试时遇到读写失败和性能下降的问题

问题：不删除tmp目录情况下，多次重复运行filebench，遇到读写失败的问题

具体描述如下，BoesFS环境下运行多次filebench如下：

测试前，df查看为可用27G：

![](../images/遇到的困难/df0.png)

第一次测试，成功，性能较好，磁盘可用19G，减少8G左右

![](../images/遇到的困难/success1.png)

![](../images/遇到的困难/df1.png)

第二次测试，成功，性能变差一档，磁盘可用13G，减少6G左右。

![](../images/遇到的困难/success2.png)

![](../images/遇到的困难/df2.png)

第三次测试，成功，性能和第二次维持，磁盘可用6.7G，减少6G左右。

![](../images/遇到的困难/success3.png)

![](../images/遇到的困难/df3.png)

第四次测试，成功，性能又变差一档，磁盘可用1.6G，减少5G左右。

![](../images/遇到的困难/success4.png)

![](../images/遇到的困难/df4.png)

第五次测试，读写失败。看起来说是，磁盘空间不够了。

![](../images/遇到的困难/fail1.png)

第六次测试，读写失败，同第五次。

![](../images/遇到的困难/fail2.png)

使用df查看磁盘使用情况，磁盘使用已经满了。。

![](../images/遇到的困难/df5.png)

下面给出native环境的对比测试

运行前：

![](../images/遇到的困难/native0.png)

第一次运行后：

![](../images/遇到的困难/native_1.png)

![](../images/遇到的困难/native1.png)

第二次运行后：

![](../images/遇到的困难/native_2.png)

![](../images/遇到的困难/native2.png)

第三次运行后：

![](../images/遇到的困难/native_3.png)

![](../images/遇到的困难/native3.png)

第四次运行后：

![](../images/遇到的困难/native_4.png)

![](../images/遇到的困难/native4.png)

第五次运行后：

![](../images/遇到的困难/native_5.png)

![](../images/遇到的困难/native5.png)

第六次运行后：

![](../images/遇到的困难/native_6.png)

![](../images/遇到的困难/native6.png)
