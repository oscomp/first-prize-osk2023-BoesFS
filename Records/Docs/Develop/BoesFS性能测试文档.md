# 测试文档

## 性能测试实现

### 测试场景一：内核源码压缩、解压、编译

#### 概述

评估沙盒文件系统的性能情况，打算沿用Mbox、Apiary和Sandfs中使用过的测试数据和测试场景，改进其测试方法，分别测试原始状态下（即没有装载Beosfs）和Beosfs场景下性能情况。

#### 测试数据

测试数据采用本项目拟采用的Linux内核4.19.280源码（这也是调研得到目前比较主流的FaaS服务器内核版本）。

#### 测试场景

测试场景包括如下三种场景：

①测试压缩Linux内核4.19.280源码的性能

```shell
tar -zcvf linux-4.19.280-image.tar.gz linux-4.19.280-image
```

②测试解压Linux内核4.19.280源码压缩包的性能

```shell
tar -zxvf linux-4.19.280-image.tar.gz
```

③测试tinyconfig编译Linux内核4.19.280的性能

```shell
make tinyconfig
```

#### 测试方法和实现

实现的测试脚本为：[perfomance_test.py](../../../Code/test/perfomance_test.py)

测试命令执行的时间采用times命令实现，具体如下：

```shell
time -p tar -zcvf linux-4.19.280-image.tar.gz linux-4.19.280-image
time -p tar -zxvf linux-4.19.280-image.tar.gz
time -p make tinyconfig
```

其输出的格式如下：

```shell
real 1.00
user 0.80
sys 0.20
```

选择real作为实际执行的时间

测试方法上，每种测试场景下首先分别跑10次，采集到每种场景下的10次测试数据，然后去掉10个测试数据中的最高的2个数据（考虑到Cache等原因带来的误差），并对剩下的8个数据取平均值，作每个场景下的最终数据。

#### 测试结果

目前采用该方法对sandfs的性能做了测试的复现，参考[sandfs.md](../Note/sandfs.md) 文档的测试部分

### 测试方法二：filebench



### 
