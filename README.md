![0.学校logo](./images/0.学校logo.png)

# BoesFS-基于eBPF实现的沙盒文件系统

### 一、基本信息

|        赛题        | [proj201 使用 eBPF 进行 serverless 场景下或 FUSE 文件系统的增强和性能优化](https://github.com/oscomp/proj201-ebpf-optimize) |
| :----------------: | :----------------------------------------------------------------------------------------------------------------------: |
| **队伍名称** |                                                          BoesFS                                                          |
| **小组成员** |                                                  杨大荣、林颀聪、孙赫辰                                                  |
| **项目导师** |                                                      施继成、郑昱笙                                                      |
| **校内导师** |                                                       夏文、李诗逸                                                       |

### 二、项目概述

#### 关于BoesFS

BoesFS，全称为Based on eBPF Sandboxing File System。BoesFS是一个面向最新计算场景，面向最新技术前沿，将eBPF技术和内核文件系统相融合，专注文件安全、具有优秀的细粒度访问控制能力、面向特权和非特权用户、能够提供接入多种实际运用场景的、用户使用友好的、高性能的沙盒文件系统。

BoesFS项目，创新的将可堆叠文件系统层WrapsFS、eBPF、ACL多种技术相结合，为文件安全和文件操作审计提供了一套解决方案。BoesFS项目还提供了一套性能测试方法和访问控制方法的方法，验证其良好的性能和优秀的控制能力。

#### *背景和意义

安全始终是伴随信息技术发展永恒的话题。不可信程序的运行往往需要提供一个可靠的运行环境。安全访问控制技术一直在不断发展。但随着云计算和容器化技术的发展，传统的安全访问控制技术已经无法满足当下业务场景的需求。

举例一个实际场景，一个云服务商为用户提供函数计算服务，例如神经网络训练模型，或者一些加密运算服务，这些未知的不可信代码可能还需要访问包括数据库在内的某些文件。这些大批量的不可信代码可能会是恶意代码，恶意操作服务器上的数据库或者文件。当然这只是很多场景中的其中一个。

面对大批量的不可信代码的运行需求，又希望能提供一个可靠的能够保证文件安全的高性能沙盒运行环境，并且这种安全策略能够很简单的自定义实现，并且可以在进程级别控制粒度和VFS抽象对象访问粒度实现。很遗憾，传统的访问控制技术难以实现，现阶段也并不存在类似成熟项目。但BoesFS在这方面开始做探索和尝试。

相比于传统的安全访问控制方式，BoesFS项目同时具有如下的优势：

- 面向文件安全和文件请求的控制和审计
- 细粒度访问控制的能力
- 允许非特权用户制定自己的控制规则
- 动态的制定安全检查规则
- 使用简单，用户友好
- 具备高性能
- 能够接入丰富上层应用场景
- 模块化设计，支持动态安装和卸载

项目更详细的介绍请参考[项目介绍文档](./Records/Docs/Task/项目介绍.md)

#### BoesFS架构简述

![BoesFS](./images/BoesFS架构.png)

上图展示了BoesFS项目的组成结构，蓝色区域为BoesFS核心部分，主要包括：

- ①BoesFS-in-Kernel，在内核为BoesFS项目提供诸如参数采集和传递、审计日志、非法请求拦截等功能。

- ②BoesFS-Agent，基于C和Golang实现的双语言版本的BoesFS客户端，负责加载字节码，形成BoesFS沙盒环境、进程管理、用户交互等诸多功能。

- ③BoesFS-Check-Module，提供基本的API导出和ACL的实现，是安全检查规则的主要逻辑。

- ④Few-Motify-in-Kernel，为了能够实现BoesFS项目所需的eBPF功能，对原生Linux内核所做的必要的修改。

  具体详细的架构设计参考[架构设计文档](./Records/Docs/Develop/BoesFS项目架构和设计.md)。

#### BoesFS-FaaS架构简述

FaaS，Function as a Service，是新一代的无服务器架构模式，面向函数即服务。开发者无需关注服务器细节，而是将业务函数托管到FaaS平台，由托管的FaaS平台负责实时创建和销毁函数实例，从按需为客户提供业务服务。

BoesFS-FaaS Platform是一个接入BoesFS沙盒的轻量级FaaS平台，是BoesFS沙盒和Serverless模式结合形成的拓展衍生应用之一。BoesFS-FaaS满足FaaS场景的如下需求：

- 高并发
- 高密部署
- 可信文件系统沙盒环境
- 细粒度访问控制
- 自定义的动态安全检查
- 低的性能开销

![BoesFS](./images/BoesFS-FaaS架构.png)

上图展示了BoesFS-FaaS的核心组件，主要包括：

- **BoesFS-Agent**。为接入主流的FaaS平台，我们对BoesFS-Agent进行了Golang语言移植和重构（BoesFS-Agent具备双语言，Golang和C）
- **BoesFS-Driver**。这是BoesFS项目位于内核的驱动部分，包括BoesFS-in-Kernel和BoesFS-Check-Module两个模块。BoesFS-Driver为BoesFS-FaaS的沙盒层提供文件保护的支持。
- **FaaS Cli**。FaaS Cli是BoesFS-FaaS的命令行触发部分。FaaS Cli提供了创建和部署函数服务的若干接口，用于和FaaS Server进行实时的交互。
- **FaaS Server**。FaaS Server是BoesFS-FaaS Platform的核心服务端，负责和其他组件进行交互，如SQL，FaaS Cli，Socket套接字文件，FDK与Function Service，BoesFS-Agent以及http事件等等。
- **FDK 和 Function Service**。Function Service是BoesFS-FaaS Platform运行的函数实例，FDK是为挂载该函数实例提供的语言工具集。形成的函数实例位于BoesFS Sandbox沙盒层，受到BoesFS Driver的保护和限制；同时通过Socket套接字和FaaS Server进行通信，接收函数请求和返回函数计算结果。

### 三、项目目标

#### 基本目标

- [x] 目标1：使用 eBPF 技术实现 serverless场景的文件系统沙盒

- [x] 目标2：提供 fine-grained 的访问控制
- [x] 目标3：允许动态 (programmatic) 的自定义安全检查
- [x] 目标4：具备低性能开销
- [x] 目标5：安全且高性能的FaaS环境

#### 实现内容

项目小组基于对赛题的解读，相关背景知识的调研，和校内导师和项目导师充分交流后，确定项目的行动项包括：

- [x] **行动项1：开发环境编译**。在4.11内核版本，Debian 9发行版上编译内核，对内核做特定的定制，搭建BoesFS项目开发环境。

- [x] **行动项2：BoesFS文件系统的设计与实现**。基于内核文件系统，实现可结合eBPF技术的内核驱动层BoesFS-in-Kernel，采集VFS API参数，允许模块化等。
- [x] **行动项3：BoesFS代理端的设计与实现**。**初赛**采用熟悉的C语言快速实现用户代理层BoesFS-Agent(C)，向用户提供自定义检查的客户端。**决赛**采用Go语言进行重构BoesFS-Agent(Go)。
- [x] **行动项4：BoesFS的eBPF支持的设计与实现**。结合eBPF技术到BoesFS文件系统，定制BoesFS项目的eBPF字节码类型和帮助函数。
- [x] **行动项5：BoesFS的eBPF字节码的设计与实现**。结合eBPF的限制和特性，设计**eBPF字节码**，实现ACL和RBAC两种访问控制模型，支持20个VFS API，支持API参数匹配，为自定义安全规则提供支持。设计**eBPF Map**，根据上述需求以及优化逻辑，设计内核字节码BoesFS-Check-Module和BoesFS-Agent的交互数据结构eBPF Maps。
- [x] **行动项6：更优秀的安全审计系统实现**。增强BoesFS-in-Kernel层，添加文件请求数据采集输出，达到一定拒绝次数关闭程序的功能实现。增加Boes-Agent，实现进程运行时动态替换安全检查规则，优秀的动态性。
- [x] **行动项7：BoesFS项目测试**。对BoesFS进行文件系统角度的文件请求测试，对BoesFS沙盒的性能测试，对BoesFS沙盒进行访问能力控制测试。
- [x] **行动项8：BoesFS应用实现，BoesFS-FaaS Platform的设计与实现**。提供支持BoesFS沙盒环境的FaaS平台，满足自定义安全规则，高并发，高密集等FaaS需求。
- [x] **行动项9：面向BoesFS-FaaS Platform，提供一组基本的通用的自定义访问控制策略**。提供一组基于BoesFS自定义安全检查的ACL和RBAC模式的规则文件，用以保护FaaS场景下的系统安全。
- [x] **行动项10：BoesFS-FaaS项目测试**。对BoesFS-FaaS从FaaS服务的相关指标进行测试，并和业内和原生性能指标进行对比。

#### 初赛内容

* [x] 在4.11内核版本，Debian 9发行版上搭建BoesFS(Flexible)项目开发环境
* [x] 实现4.11支持BoesFS项目模块化的实现
* [x] 实现内核驱动层BoesFS的7个API的参数采集
* [x] BoesFS的eBPF类型注册和帮助函数实现
* [x] BoesFS-Agent的C语言版本快速实现
* [x] 安全检查模块Check Module的实现，访问控制模型ACL的简单实现
* [x] eBPF Map的设计
* [x] BoesFS简单的文件系统性能测试
* [x] BoesFS简单的访问控制能力测试

#### 决赛内容

* [x] **覆盖所有文件请求的BoesFS沙盒实现**。在BoesFS-in-Kernel，调研Linux内核全部VFS API，确定并实现内核驱动层BoesFS的20个API的参数采集。对应的，对BoesFS-Agent做了拓展和支持。初赛仅支持7个
* [x] **完整实现BoesFS-Check-Module访问控制模型**。完善初赛的简单ACL，实现参数匹配功能，实现RBAC访问控制模型。根据上述需求，设计eBPF Map，并实现了eBPF字节码。初赛仅实现简单的ACL。
* [x] **BoesFS-Agent双语言实践**。BoesFS-Agent(C)的Golang版本移植BoesFS-Agent(Go)的实现，Go语言便于进程管理优秀，简洁且便于后续维护，容易接入FaaS。初赛使用C语言快速开发。
* [x] **更优秀的安全审计系统实现，动态，日志，终止**。增加Boes-Agent，实现进程运行时动态替换安全检查规则，优秀的动态性。增强BoesFS-in-Kernel层，添加文件请求数据采集输出，达到一定拒绝次数关闭程序的功能实现。初赛没有实现类似功能，或者功能实现的demo有误。
* [x] **BoesFS系统性能优化**。使用perf定位分析系统瓶颈，BoesFS-in-Kernel的优化实现，BoesFS-Check-Module的字节码查询优化实现。初赛的性能开销为24%左右，决赛的性能开销为...左右。
* [x] **BoesFS应用实现，BoesFS-FaaS Platform的设计与实现**。提供支持BoesFS沙盒环境的FaaS平台，满足自定义安全规则，高并发，高密集等FaaS需求。
* [x] **BoesFS项目测试**。实现对BoesFS进行文件系统角度的文件请求测试，对BoesFS沙盒的性能测试，对BoesFS沙盒进行访问能力控制测试。初赛仅基于filebench做简单的一次测试，决赛基于多种方法filebench，内核源码压缩解压编译（extfuse和sandfs论文方法），top性能监测等多个维度展示了BoesFS项目性能。初赛功能测试仅对初赛的实现点测试，决赛的功能测试涵盖项目全部实现点。
* [x] **BoesFS-FaaS项目测试**。对BoesFS-FaaS从FaaS服务的相关指标进行测试，并和业内和原生性能指标进行对比。
* [ ] **更多使用方向和应用场景的探索的进行时**。在探索未来展望，比如有在开展网络和设备保护的调研和学习。

#### 未来展望

* [ ] 展望1：将BoesFS(Flexible)移植到Debian 11发行版，内核5.10上，实现BoesFS(Normal)，跨平台移植。
* [ ] 展望2：接入更多的实际运用场景，包括但不限于：1.安全检测功能。2.复杂场景下的智能IO请求控制。3.网络和文件设备保护的深入探索。4.构建文件请求的数据集，提供异常检测算法。
* [ ] 展望3：面向Serverless，探索更多和容器融合的方式，或许不是取代容器，相辅相成，实现更安全的容器。

### *四、完成情况

项目实现目标上的完成情况如下：

| 实现内容 | 完成情况          | 说明                                                                                                                                                                                                 |
| -------- | ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 目标1    | 大致完成（≈70%） | 结合eBPF + Wrapfs，实现了7个API自定义检查的沙盒文件系统，暂时未融合serverless。已经可以完整运行，决赛完成所有API添加，和包括但不局限于serverless场景的融合。                                         |
| 目标2    | 基本完成（≈90%） | 在已经实现的7个API，均能够成功实现进程级别的细粒度访问控制。并且在VFS最底层对象上进行VFS请求的deny/allow，实现最细粒度的访问控制。                                                                   |
| 目标3    | 基本完成（≈80%） | 已经支持ACL模式/原生字节码两种方式进行自定义安全检查，同时提供交互和非交互两种模式。但动态性上还不够灵活，运行中的进程无法再切换检查规则，决赛完成完全动态。                                         |
| 目标4    | 有待完成（≈60%） | 基于内核文件系统，性能开销理论上不会太大。但目前项目的实现上能完成正常功能，但在性能测试上出现一些问题，暂时没有找到原因。决赛需要对性能优化上做改进，同时字节码检查模块等设计上仍有性能优化的空间。 |

项目实现内容上的完成情况如下：

| 实现内容 | 对应目标            | 完成情况 | 说明                                                                     |
| -------- | ------------------- | -------- | ------------------------------------------------------------------------ |
| 行动项1  | 目标1               | 完成     | 项目开发环境的搭建，难点在于BoesFS对应的内核定制与编译                   |
| 行动项2  | 目标1、目标2、目标4 | 部分完成 | 设计好了整个驱动层，实现了其中7个常用VFS API的采集，                     |
| 行动项3  | 目标3               | 完成     | 基本实现BoesFS客户端完整功能                                             |
| 行动项4  | 目标1、目标3        | 完成     | 定制了BoesFS项目所需要的eBPF类型和帮助函数                               |
| 行动项5  | 目标3               | 部分完成 | 完成基于ACL的eBPF字节码检查模块实现                                      |
| 行动项6  | 目标3               | 部分完成 | 实现了审计日志和关闭异常进程，但关闭异常进程存在问题                     |
| 行动项7  | 目标3               | 部分完成 | 实现了大部分Go的重构工作，但还没完整跑起来                               |
| 行动项8  | 目标4               | 部分完成 | 完成了简单的性能测试，遇到待解决的性能问题，还没结合serverless场景       |
| 行动项9  | 目标2               | 部分完成 | 设计了访问控制测试方法，完成了简单的访问控制测试，还没结合serverless场景 |
| 行动项10 | 目标1               | 待完成   |                                                                          |
| 行动项11 | 目标1               | 待完成   | 基于实现的BoesFS可以接入更多的实际运用场景                               |

### *五、测试结果

#### 性能测试

|                         | native   | boesfs   | compare |
| ----------------------- | -------- | -------- | ------- |
| 每秒流操作数（ops/s）   | 7191.683 | 5782.563 | -19.6%  |
| IO总带宽（mb/s）        | 170.900  | 137.000  | -19.8%  |
| 流操作响应时间（ms/op） | 23.333   | 28.933   | -24.0%  |

上表是初赛阶段的BoesFS的性能测试结果。初赛阶段所实现的BoesFS带来的性能开销在20% - 24%以内。值得一提的是，后续阶段我们会解决BoesFS存在的内存耗尽和磁盘耗尽的问题，BoesFS带来的性能开销会比这个数值更为降低。

与一些其他传统的安全访问控制方法的开销进行对比，以①SCI（基于PTRACE），②用户态沙盒（基于FUSE）为例，可以看到基于eBPF和WrapFS内核态文件系统的方式有很好的性能优势。

| 安全访问控制方式 | 基于的方式                 | 性能开销 |
| ---------------- | -------------------------- | -------- |
| SCI              | PTRACE                     | <50%     |
| 用户态沙盒       | FUSE用户态文件系统         | <80%     |
| BoesFS           | eBPF、WrapFS内核态文件系统 | 19%-24%  |

性能测试详细内容请参考：[BoesFS性能测试文档](./Records/Docs/Develop/BoesFS性能测试文档.md)

#### 访问能力控制测试

![](./images/访问控制测试结果.png)

在访问控制测试中，在随机生成的目录树下，根据随机生成的ACL规则，所有生成文件访问请求都被正确的按照ACL的逻辑进行了放行或者拦截，准确率为100%，访问控制测试全部通过。初赛阶段的BoesFS已经能够正确的实现进程级别的访问控制粒度的文件请求的ACL的逻辑，拦截ACL所不允许的所有非法文件请求，具备优秀的访问控制能力，达到预期的初赛访问控制能力的要求。

访问控制测试详细内容请参考：[BoesFS访问控制测试文档](./Records/Docs/Develop/BoesFS访问控制测试文档.md)

### *六、功能展示

演示流程

- 实验机器介绍
- 下载gitlab仓库源码
- 自动化部署make.sh：BoesFS-in-Kernel、BoesFS-Agent、BoesFS-Check-Module的编译
- 假设你是系统管理员root：想提供boesfs服务，跑起内核模块，设置boes用户的使用
- 假设你现在是任意普通用户boes，现在面对不可信的运行环境
  - 非交互模式
    - 实际运用场景 -> ACL访问规则定制
    - 正确拦截了非法访问请求
    - 查看审计日志功能
  - 交互模式
    - 实际运用场景 -> ACL访问规则定制
    - 正确拦截了非法访问请求
    - 查看审计日志功能
- 假设你是系统管理员root：不想再使用boesfs服务，卸载内核模块，还原最原始的native环境

![演示gif](./images/演示.gif)

[演示视频链接](https://pan.baidu.com/s/1FXMIoRfOeiXZFixS8hBpUQ?pwd=90qh)

### *七、项目文档 / BoesFS Pages

#### *初赛文档PDF

[BoesFS设计开发文档（初赛）](./BoesFS设计开发文档（初赛）.pdf)

#### BoesFS Pages

- 1 项目索引

  - [1.1 BoesFS项目代码](./Code)
  - [1.2 BoesFS项目测试代码](./Code/test)
  - [1.3 项目问题寻求帮助](./Records/QA)
  - [1.4 项目每周会议纪要](./Records/Meeting-Minutes)
  - 1.5 BoesFS项目维护仓库
    - [1.5.1 BoesFS · GitLab 比赛验收仓库](https://gitlab.eduxiji.net/202318123111316/project1466467-176078)
    - [1.5.2 BoesFS · Gitee 日常开发仓库](https://gitee.com/yang-darong/boesfs)
- [2 项目内容](./Records/Docs/Task)

  - [2.1 项目介绍](./Records/Docs/Task/项目介绍.md)
  - [2.2 项目分工情况](./Records/Docs/Task/项目分工.md)
  - [2.3 项目进度同步](./Records/Docs/Task/进度同步.md)
- [3 项目过程中资料调研和学习](./Records/Docs/Note)

  - [3.1 ebpf技术调研学习](./Records/Docs/Note/ebpf.md)
  - [3.2 Wrapfs文件系统代码分析](./Records/Docs/Note/wrapfs.md)
  - [3.3 Sandfs文件系统分析](./Records/Docs/Note/sandfs.md)
  - [3.4 Linux内核相关内容学习](./Records/Docs/Note/kernel.md)
  - [3.5 serverless和Faas场景相关内容](./Records/Docs/Note/serverless.md)
  - [3.6 文件系统测试相关内容学习](./Records/Docs/Note/testbench.md)
  - [3.7 perf性能分析学习](./Records/Docs/Note/perf.md)
  - [3.8 FaaS测试相关内容学习](./Records/Docs/Note/RunD.md)
  - [3.9 传统安全手段secccomp学习](./Records/Docs/Note/seccomp-bpf.md)
  - [3.10 设备和网络文件保护调研学习](./Records/Docs/Note/file.md)
  - [3.11 核心调研概要总结](./Records/Docs/Develop/BoesFS调研概要.md)
- [4 BoesFS项目开发和设计](./Records/Docs/Develop/)

  - [4.1 BoesFS项目架构与设计](./Records/Docs/Develop/BoesFS项目架构和设计.md)
  - [4.2 BoesFS项目环境搭建](./Records/Docs/Develop/BoesFS项目环境搭建.md)
  - 4.3 BoesFS模块设计与实现
    - [4.3.1 BoesFS-Agent模块设计开发文档](./Records/Docs/Develop/BoesFS-Agent开发文档.md)
    - [4.3.2 BoesFS-in-Kernel模块设计开发文档](./Records/Docs/Develop/BoesFS-in-Kernel开发文档.md)
    - [4.3.3 BoesFS-Check-Module模块设计开发文档](./Records/Docs/Develop/BoesFS-Check-Module开发文档.md)
    - [4.3.4 Few-Motify-in-Kernel模块设计和开发文档](./Records/Docs/Develop/Few-Motify-in-Kernel开发文档.md)
    - [4.3.5 BoesFS-FaaS模块设计和开发文档](./Records/Docs/Develop/BoesFS-FaaS开发文档.md)
- 5 BoesFS项目测试
  - [5.1 BoesFS性能测试文档](./Records/Docs/Develop/BoesFS性能测试文档.md)
  - [5.2 BoesFS访问控制测试文档](./Records/Docs/Develop/BoesFS访问控制测试文档.md)
- [6 BoesFS使用手册](./Records/Docs/Develop/BoesFS使用手册.md)
- [7 BoesFS项目开发过程遇到的困难](./Records/Docs/Develop/BoesFS项目开发遇到的困难.md)

### 八、目录索引

```shell
.
├── Code # 项目代码
├── LICENSE
├── README.md
├── Records # 比赛过程中的所有记录文件
│   ├── Docs # 开发文档、项目管理文档、笔记和总结
│   ├── Meeting-Minutes # 会议纪要
│   ├── QA # 问题和回答
│   ├── README.md
│   ├── Reference # 参考资料
│   └── Report # 项目汇报文件
└── images
```
