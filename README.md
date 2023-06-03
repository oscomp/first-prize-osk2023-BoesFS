![0.学校logo](./images/0.学校logo.png)

# BoesFS-基于eBPF实现的沙盒文件系统

### 一、基本信息

|        赛题        | proj201 使用 eBPF 进行 serverless 场景下或 FUSE 文件系统的增强和性能优化 |
| :----------------: | :-----------------------------------------------------------------------: |
| **队伍名称** |                                  BoesFS                                  |
| **小组成员** |                          杨大荣、林颀聪、孙赫辰                          |
| **项目导师** |                              施继成、郑昱笙                              |
| **课内导师** |                               夏文、李诗逸                               |

### 二、项目概述

![BoesFS](./images/BoesFS架构.png)

（TODO）

### 三、赛题完成情况

#### 项目目标

- 目标1：使用 eBPF 技术实现 serverless场景的文件系统沙盒
- 目标2：提供 fine-grained 的访问控制
- 目标3：允许动态 (programmatic) 的自定义安全检查
- 目标4：具备低性能开销

项目实现目标上的完成情况如下：

| 实现内容 | 完成情况         | 说明                                                         |
| -------- | ---------------- | ------------------------------------------------------------ |
| 目标1    | 大致完成（≈60%） | 结合eBPF + Wrapfs，实现了7个API自定义检查的沙盒文件系统，暂时未融合serverless。已经可以完整运行，决赛完成所有API添加，和包括但不局限于serverless场景的融合。 |
| 目标2    | 基本完成（≈90%） | 在已经实现的7个API，均能够成功实现进程级别的细粒度访问控制。并且在VFS最底层对象上进行VFS请求的deny/allow，实现最细粒度的访问控制。 |
| 目标3    | 基本完成（≈80%） | 已经支持ACL模式/原生字节码两种方式进行自定义安全检查，同时提供交互和非交互两种模式。但动态性上还不够灵活，运行中的进程无法再切换检查规则，决赛完成完全动态。 |
| 目标4    | 基本完成（≈70%） | 基于内核文件系统，性能开销理论上不会太大，但字节码检查模块等设计上仍有性能优化的空间。 |

#### 项目实现内容

- 行动项1：在4.11内核版本，Debian 9发行版上编译内核，搭建BoesFS(Flexible)项目开发环境
- 行动项2：基于内核文件系统，实现可结合eBPF技术的内核驱动层BoesFS-in-Kernel，采集VFS API参数，允许模块化等
- 行动项3：用C语言快速实现用户代理层BoesFS-Agent，向用户提供自定义检查的客户端
- 行动项4：结合eBPF技术到BoesFS-in-Kernel，定制BoesFS的eBPF字节码类型和帮助函数
- 行动项5：编写eBPF字节码，根据BoesFS项目的ACL/RBAC权限控制需求，设计内核字节码Check Module和BoesFS-Agent的交互数据结构eBPF Maps
- 行动项6：更智能化的安全审计系统实现，增强BoesFS-in-Kernel层，添加log日志，达到一定拒绝次数关闭程序等功能
- 行动项7：BoesFS-Agent的Golang实现（C to Golang）
- 行动项8：搭建FaaS场景，测试文件系统沙盒处理复杂，大计算量，大IO量的文件系统性能
- 行动项9：面向FaaS场景，提供一组基本的通用的自定义访问控制策略，验证访问控制功能
- 行动项10：将BoesFS(Flexible)移植到Debian 11发行版，内核5.10上，实现BoesFS(Normal)，跨平台移植。
- 行动项11：不仅仅局限于访问控制模型，接入更多的实际运用场景，包括但不限于：1.安全检测功能。2.复杂场景下的智能IO请求控制。3.其他

项目实现内容上的完成情况如下：

| 实现内容 | 对应目标 | 完成情况 | 说明 |
| -------- | -------- | -------- | ---- |
| 行动项1  |          |          |      |
| 行动项2  |          |          |      |
| 行动项3  |          |          |      |
| 行动项4  |          |          |      |
| 行动项5  |          |          |      |
| 行动项6  |          |          |      |
| 行动项7  |          |          |      |
| 行动项8  |          |          |      |
| 行动项9  |          |          |      |
| 行动项10 |          |          |      |
| 行动项11 |          |          |      |



### 四、项目文档 / BoesFS Pages

- 1 项目索引

  - [1.1 BoesFS项目代码](./Code)
  - [1.2 BoesFS项目测试代码](./Code/test)
  - [1.3 项目问题寻求帮助](./Records/QA)（TODO！！）
  - [1.4 项目每周会议纪要](./Records/Meeting-Minutes)
  - 1.5 BoesFS项目维护仓库
    - [1.5.1 BoesFS · GitLab 比赛验收仓库](https://gitlab.eduxiji.net/202318123111316/project1466467-176078)
    - [1.5.2 BoesFS · Gitee 日常开发仓库](https://gitee.com/yang-darong/boesfs)
- [2 项目内容](./Records/Docs/Task)

  - [2.1 项目介绍](./Records/Docs/Task/项目介绍.md)（TODO！！）
  - [2.2 项目分工情况](./Records/Docs/Task/项目分工.md)
  - [2.3 项目进度同步](./Records/Docs/Task/进度同步.md)
- [3 项目过程中资料调研和学习](./Records/Docs/Note)

  - [3.1 ebpf技术调研学习](./Records/Docs/Note/ebpf.md)
  - [3.2 Wrapfs文件系统代码分析](./Records/Docs/Note/wrapfs.md)
  - [3.3 Sandfs文件系统分析](./Records/Docs/Note/sandfs.md)
  - [3.4 Linux内核相关内容学习](./Records/Docs/Note/kernel.md)
  - [3.5 serverless和Faas场景相关内容](./Records/Docs/Note/serverless.md)
  - [3.6 测试相关内容调研](./Records/Docs/Note/testbench.md)
  - 3.7 访问控制模型学习（TODO）
- [4 BoesFS项目开发和设计](./Records/Docs/Develop/)

  - [4.1 BoesFS项目架构与设计](./Records/Docs/Develop/BoesFS项目架构和设计.md)
  - [4.2 BoesFS项目环境搭建](./Records/Docs/Develop/BoesFS项目环境搭建.md)
  - 4.3 BoesFS模块设计与实现
    - [4.3.1 BoesFS-Agent模块设计开发文档](./Records/Docs/Develop/BoesFS-Agent开发文档.md)
    - [4.3.2 BoesFS-in-Kernel模块设计开发文档](./Records/Docs/Develop/BoesFS-in-Kernel开发文档.md)
    - [4.3.3 BoesFS-Check-Module模块设计开发文档](./Records/Docs/Develop/BoesFS-Check-Module开发文档.md)
    - [4.3.4 Few-Motify-in-Kernel模块设计和开发文档](./Records/Docs/Develop/Few-Motify-in-Kernel开发文档.md)
- 5 BoesFS项目测试

  - [5.1 BoesFS性能测试文档](./Records/Docs/Develop/BoesFS性能测试文档.md)（TODO）
  - [5.2 BoesFS访问控制测试文档](./Records/Docs/Develop/BoesFS访问控制测试文档.md)（TODO）
- [6 BoesFS使用手册](./Records/Docs/Develop/BoesFS使用手册.md)（TODO）
- [7 BoesFS项目开发过程遇到的困难](./Records/Docs/Develop/BoesFS项目开发遇到的困难.md)（TODO）

### 五、目录索引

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
