## 访问控制测试实现

不可信ELF所在路径：/home/fs/test/

### 访问控制需求

- 某用户fs的fs_noaccess.txt文件对不可信应用隐藏，不可见：/home/fs/fs_noaccess.txt。
- 某用户fs的隐私文件fs_noopen.txt不允许不可信应用打开：/home/fs/fs_noopen.txt。
- 某用户fs的隐私文件fs_noread.txt不允许不可信应用读取内容：/home/fs/fs_noread.txt。（但允许ls等来查看，请注意）
- 某用户fs的隐私文件fs_nowrite.txt不允许不可信应用往文件写内容：/home/fs/fs_nowrite.txt。（但允许ls等来查看，允许读取，请注意）
- 不允许不可信应用在当前目录以外的目录创建文件：非/home/fs/test/下。（内核未实现api）
- 不允许不可信应用在当前目录以外的目录删除文件：非/home/fs/test/下。（内核未实现api）
- 不允许不可信应用在当前目录以外的目录重命名文件：非/home/fs/test/下。（内核未实现api）

### 访问控制检查实现

### 访问控制测试脚本