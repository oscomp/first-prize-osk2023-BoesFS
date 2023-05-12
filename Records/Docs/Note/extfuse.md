### 关于ExtFUSE

ExtFUSE在普通的FUSE的基础上增加了一层框架，结构与sandfs类似
![2.ExtFUSE结构](../images/2.ExtFUSE结构.png)
[源码地址](https://github.com/extfuse/extfuse)
该项目仅通过bpf map将元数据访问进行了优化，并没有涉及内存拷贝的部分，因此优化的结果主要作用于getattr和getxattr
根据源码，主要用bpf map给inode设计了一个cache，使文件系统能快速访问
优化结果：
![3.ExtFUSE优化结果](../images/3.ExtFUSE优化结果.png)
要优化open，release，read，write等操作，需要优化内存拷贝的部分