# BoesFS使用手册

## BoesFS项目安装方法

在通过git clone下载完BoesFS项目后，进入到目录中，在目录下执行以下命令以安装整个BoesFS项目。

```shell
cd Code
./make.sh
```

在某些情况下，可能会需要重新安装某些模块（比如用户修改了BoesFS-Agent的源代码需要重新按照模块），此时可以在运行该安装脚本时带上参数，格式如下。

```shell
./make.sh [1 | 2 | 3]
```
当选择参数为1时，脚本会自动编译BoesFS-in-Kernel模块。
当选择参数为2时，脚本会自动编译BoesFS-Agent模块。
当选择参数为3时，脚本会自动编译BoesFS-Check-Module模块，并将其中的bpf prog文件复制到BoesFS-Agent中供其使用。

## BoesFS-in-Kernel的安装

BoesFS-in-Kernel是以内核模块的形式运行的，因此在使用BoesFS-Agent前，应该先把BoesFS-in-Kernel装载入模块中，装载命令如下：

```shell
sudo insmod ./BoesFS-in-Kernel/boesfs.ko user={用户名},limit={内存锁大小}
```
其中用户名应该填入当前的用户名，内存锁大小是为了控制用户有足够的空间加载bpf prog，建议为128或以上。

也可以通过修改in.sh，再运行的方式来装载BoesFS-in-Kernel，装载命令为：

```shell
sh in.sh
```

***

注意：使用BoesFS-Agent一定要先检查是否已经装载了BoesFS-in-Kernel，如果未装载，BoesFS-Agent无法将bpf prog加载使用，检查命令如下：

```shell
sudo lsmod
```

如果模块中存在boesfs，如下图所示，则已装载BoesFS-in-Kernel

![装载成功](../images/使用手册/lsmod.png)

***

> 此外，初次装载后需要重新登陆，使内存锁的修改生效

## BoesFS-Agent使用

> 使用前前先检查是否已装载BoesFS-in-Kernel

BoesFS-Agent分为交互模式和非交互模式，下面将分别列出使用方法：

### 交互模式（interactive mode）

该模式下，启动后会出现一个交互页面，可以不断与界面交互来运行并检查不可信二进制程序。启动前请先进入BoesFS-Agent目录：

```shell
cd BoesFS-Agent
```

#### 启动命令

启动交互模式的命令非常简单，它需要用户不指定各种参数来运行安装后生成boesfs二进制程序，启动命令如下：

```shell
./boesfs
```

#### 使用说明

启动后可以看到以下菜单
![菜单](../images/使用手册/菜单.png)

菜单中提供了8个选项，分别为：

1）设置ebpf prog程序的使用模式
2）设置运行不可信二进制程序时BoesFS的挂载目录
3）设置是否打印准备运行不可信二进制程序前的准备工作信息
4）设置是否开启触发安全警报过多时杀死子进程的功能
5）设置是否启用日志
6）在后台运行不可信二进制程序
7）打印运行的不可信二进制程序的输出信息
8）退出程序

**1）设置ebpf prog程序的使用模式**。分为用户自定义模式和ACL模型控制模式。用户自定义模式下，BoesFS-Agent会自动重新编译prog目录下的user_prog.c，并使用生成的user_prog.o作为bpf prog；ACL模式下BoesFS-Agent会使用acl/prog/acl_prog.o，并以./acl/model/model.txt作为ACL的模型文件，以./acl/model/policy.txt作为ACL的策略文件。**默认值为ACL模式**

**2）设置运行不可信二进制程序时BoesFS的挂载目录**。在运行不可信二进制程序时，仅在BoesFS的挂载目录下的文件操作会被检查。**默认目录为"/"**

**3）设置是否打印准备运行不可信二进制程序前的准备工作信息**。在运行不可信二进制程序前，BoesFS-Agent会通过一系列的操作创建一个环境供其运行，该选项用于设置是否打印出准备工作的信息，方便调试。**默认值为否**

**4）设置是否开启触发安全警报过多时杀死子进程的功能**。BoesFS-Agent提供了一个提前关闭运行该二进制程序的进程的国内。若选择开启这一功能，必须设置一个阈值，当二进制程序触发的安全警报超过这个阈值时（目前阈值的设置不能超过9999），会杀死运行该二进制程序的进程，从而停止该程序的运行。**默认值为不启用**

**5）设置是否启用日志**。若选择开启该功能，BoesFS-in-Kernel会将记载的文件操作信息输出到当前目录的log目录下的文件中，得到的log文件名为“当前运行的不可信二进制程序名_进程pid.txt”，但是开启此功能对性能有一定程度上的影响，因此不建议用户开启此功能。**默认值为不启用**

**6）在后台运行不可信二进制程序**。交互模式的主要功能。选择该选项后，需要输入运行该二进制程序的命令，随后BoesFS-Agent就会根据模式，挂载目录等，创建一个环境以供不可信二进制程序运行。在交互模式下，BoesFS-Agent通过将不可信二进制程序运行在后台，达到多个不可信二进制程序并行运行的目的。

**7）打印运行的不可信二进制程序的输出信息**。交互模式下运行不可信二进制程序都是在后台，因此BoesFS-Agent在result目录下，新建了一个名为“运行的不可信二进制程序名.txt”的文件存放二进制程序的输出和错误信息（再次运行相同的程序会覆盖原结果文件）。而该选项则会将将最新生成的结果打印在屏幕上（若需要查看此前运行的程序的输出，可以从result文件夹中查找）。

**8）退出程序**。选择该选项后，程序退出。

### 非交互模式（interactive mode）

该模式下，启动后不再出现一个交互页面，不可信二进制程序将在前台运行，并输出结果在命令行中。启动前请先进入BoesFS-Agent目录：

```shell
cd BoesFS-Agent
```

#### 启动命令

启动交互模式的命令非常简单，它需要用户不指定各种参数来运行安装后生成boesfs二进制程序，启动命令如下：

```shell
./boesfs -d 挂载目录 [-ubpfprog路径 | -a | -k数字 | -l | -v] 运行二进制程序的命令
```

#### 使用说明

所有可以使用的参数如下：

**-d**为必选参数，需要指定boesfs文件系统要挂载到的目录，后续bpf prog对参数的检查只会针对该目录下的路径进行检查。

**-u**为可选参数，选择该参数后，BoesFS-Agent将进入用户自定义bpf prog模式，需要
指定bpf prog二进制程序的**绝对**路径在-u后（注意不能用空格隔开），在开始运行二进制程序时，BoesFS-Agent将会以该bpf程序作为检查规则对二进制程序的文件操作行为进行检查。

**-v**为可选参数，在加上该参数时，BoesFS-Agent将在运行二进制程序前在命令行界面中打印出运行不可信二进制程序前的准备工作信息。

**-a**为可选参数，选择该参数后，BoesFS-Agent将进入acl模型控制模式，BoesFS-Agent将直接读取当前目录下的model.txt和policy.txt文件，解析文件中定义的ACL模型和策略作为检查规则，并读取prog目录下的acl_prog.o作为bpf prog二进制文件对二进制程序的文件操作行为进行检查。

**-l**为可选参数，在加上该参数时，BoesFS-Agent将在运行二进制程序时通知boesfs文件系统对二进制程序的所有文件操作进行记录。

**-k**为可选参数，需要在-k后指定数字（注意不能用空格隔开），在加上该参数时，BoesFS-Agent将在运行二进制程序时通知boesfs文件系统对每次二进制程序的非法访问进行计数，当非法访问达到用户设定的数量时，boesfs文件系统会将子进程杀死以停止二进制程序的运行。

**运行二进制程序的命令**必须指定，以供BoesFS-Agent在设定好沙盒环境后执行用户要运行的二进制程序。

若以上的必选参数和运行二进制程序的命令没有完全给出或出现错误，或者用户同时指定了两种模式时，BoesFS-Agent将在命令行中打印出BoesFS-Agent的非交互界面用法以供用户查看。

### 修改用户自定义模式的规则

如果要修改用户自定义模式的bpf prog，非交互模式下需要自己提供字节码文件（一般为.o格式），然后在-u后加上该文件的绝对路径；交互模式下只需要修改prog目录下的user_prog.c，再重新选择一次用户自定义模式即可

如果要修改检查规则（即bpf prog中bpf map的内容），非交互模式下需要到non_interact.c文件第302行的if(){}中修改代码，交互模式下需要到interact.c文件第319行的else{}中修改代码；然后重新安装BoesFS-Agent，提供的bpf map操作函数如下：

|函数名|作用|参数|返回值|
|-|-|-|-|
|int ebpf_data_next(ebpf_ctxtext_t *ctxtext, void *key, void *next, int idx)|获取bpf map的下一个key|ctxtext：指向维护bpf prog和bpf map的结构体指针，key：指向map中key的指针，next：获取的下一个key存入的地址，idx：选择的map号|成功：0；失败：-1|
|int ebpf_data_lookup(ebpf_ctxtext_t *ctxtext, void *key, void *val, int idx)|根据key在bpf map中查找对应的值|ctxtext：指向维护bpf prog和bpf map的结构体指针，key：指向map中key的指针，val：获取的值存入的地址，idx：选择的map号|成功：0；失败：-1|
|int ebpf_data_update(ebpf_ctxtext_t *ctxtext, void *key, void *val, int idx, int overwrite)|根据key在bpf map中更新对应的值|ctxtext：指向维护bpf prog和bpf map的结构体指针，key：指向map中key的指针，val：指向要更新的值的地址，idx：选择的map号，overwrite：是覆盖写还是非覆盖写的标志|成功：0；失败：-1|
|int ebpf_data_delete(ebpf_ctxtext_t *ctxtext, void *key, int idx)|根据key在bpf map中查找对应的值|ctxtext：指向维护bpf prog和bpf map的结构体指针，key：指向map中key的指针，idx：选择的map号|成功：0；失败：-1|

### 修改acl模式的规则

如果要修改acl模式下的检查规则，只需修改./acl/model/model.txt和./acl/model/policy.txt

***

model.txt是acl模型文件，它内部需要定义检查字段，规则类型和比较字段，model.txt的格式如下

```txt
[request_definition]
r = {检查字段}

[policy_definition]
p = {检查字段}

[policy_effect]
e = {规则类型}

[matchers]
m = {比较字段}

```
注意文件不能有多余的回车、注释等，{}中的部分可以任意使用除回车外的空白符。

检查字段可写入3个字段，分别为"sub"、"obj"和"act"，中间用","隔开，至少写入两个字段，字段不能重复，例如
```txt
sub, act
```
规则类型分为两种：黑名单规则和白名单规则，其中黑名单规则对应的字符串为"e=!some(where(p.eft\==deny))"，白名单对应的字符串为"e=some(where(p.eft\==allow))"。

比较字段分为四类，对应的字符串和比较规则如下所示：
|字符串|比较规则|
|-|-|
|r.sub\==p.sub&&r.obj\==p.obj&&r.act\==p.act|二进制文件名，路径和文件操作都对应相等|
|r.sub\==p.sub&&r.obj\==p.obj|二进制文件名和路径都对应相等|
|r.sub\==p.sub&&r.act\==p.act|二进制文件名和文件操作都对应相等|
|r.obj\==p.obj&&r.act\==p.act|路径和文件操作都对应相等|

以上的识别结果将被存入到acl_prog.o中的model map中，acl_prog.o将根据该结果得到安全检查的规则（**详情见BoesFS-Check-Module开发文档**）

***

policy.txt是acl模型文件，它内部需要定义检查规则，其中一行定义一条检查规则，policy.txt每条规则的格式如下：
```txt
p, {不可信二进制程序名,} {路径名, } {文件操作, } [file/dir] , [allow/deny] 
```

在"p,"后面首先应该写检查字段。如果在模型文件的检查字段中定义了sub，则规则中必须有{不可信二进制程序名,}；同理，如果在模型文件的检查字段中定义了obj，则规则中必须有{路径名, }；如果在模型文件的检查字段中定义了act，则规则中必须有{文件操作, }。

注意，路径名需要是绝对路径名，文件操作目前支持如下8个字段。
|文件操作|含义|
|:-:|:-:|
|read|允许或禁止read操作|
|lookup|允许或禁止lookup操作|
|write|允许或禁止write操作|
|open|允许或禁止open操作|
|mkdir|允许或禁止mkdir操作|
|unlink|允许或禁止unlink操作|
|rmdir|允许或禁止rmdir操作|
|default|允许或禁止所有操作|

字段[file/dir]必须添加，它关系到用户填入的该路径是用于限制这个路径本身还是这个路径下的所有子目录和子文件。如果是"file"，则对路径的限制仅限于该路径本身，如果是"dir"，则对该路径的限制仅限于该路径（不包括自身）以下的所有子目录和子文件。

字段[allow/deny]必须添加，若使用allow字段，则仅当使用白名单规则时，该规则生效，即允许该不可信二进制程序对该路径/子目录和文件进行该文件操作，若使用deny字段，则仅当使用黑名单规则时，该规则生效，即禁止该不可信二进制程序对该路径/子目录和文件进行该文件操作。

