#include <linux/fs.h>
#include "boesfs.h"
#include <linux/namei.h>

/**
 * @brief Get the absolute path from path struct object
 *        从path结构（boesfs 和 bfs均可）中得到对应的绝对路径名
 * 
 * @param taget_path 目标的path结构
 * @return char* 得到的绝对路径名
 */

char * get_absolute_path_from_path_struct(struct path * target_path, void *path_buf){
    // void *path_buf = vmalloc(PATH_MAX);
    // if (IS_ERR(path_buf)) {
	// 	printk("Error: Failed to alloc memory for file path\n");
	// 	return NULL;
	// }

	if(path_buf == NULL){
		printk("Error: Failed with buf for file path\n");
		return NULL;
	}

    char * ab_path = d_path(target_path, (char *)path_buf, PATH_MAX);
	if (!ab_path) {
		printk("Error: Failed to get name from path!\n");
		// vfree((void *)path_buf);
        return NULL;
	}

	// vfree((void *)path_buf);
    return ab_path;
}


/**
 * @brief Get the absolute path from file struct object
 *        从file对象（boesfs 和 bfs均可）得到其对应的绝对路径名
 * 
 * @param taget_file 目标文件
 * @return char* 绝对路径名
 */
char * get_absolute_path_from_file_struct(struct file * target_file, void *path_buf){
    // void *path_buf = vmalloc(PATH_MAX);
	// if (IS_ERR(path_buf)) {
    //     printk("Error: Failed to alloc memory for file path\n");
	// 	return NULL;
	// }

	if(path_buf == NULL){
		printk("Error: Failed with buf for file path\n");
		return NULL;
	}

	char * ab_path = file_path(target_file, (char *)path_buf, PATH_MAX);
	if (!ab_path) {
		printk("Error: Failed to get name from file!\n");
		// vfree((void *)path_buf);
        return NULL;
	}

	// vfree((void *)path_buf);
    return ab_path;
}

/**
 * @brief Get the absolute path from  struct object
 *        从file对象（boesfs）得到其对应的绝对路径名
 * @param target_boesfs_dentry 
 * @return char* 
 */
char * get_absolute_path_from_dentry_struct(struct dentry * target_boesfs_dentry, void *path_buf){
	// 主要思路有两个
	// 1. boesfs dentry -> get lower path
	// 成功。但前提是boesfs dentry已经绑定过lower path了，什么时候绑定过呢?

	// 2. boesfs dentry -> dget_parent: boesfs parent_dentry -> get lower path: bfs parent_path -> 
	// 	  vfs_path_lookup: bfs low path -> get_absolute_path_from_path_struct
	// 失败。create为例，此时底层文件系统还没有这个文件，会lookup failed，

	char * ab_path;
	struct path lower_path;

	if(path_buf == NULL){
		printk("Error: Failed with buf for file path\n");
		return NULL;
	}

	boesfs_get_lower_path(target_boesfs_dentry, &lower_path);

	ab_path = get_absolute_path_from_path_struct(&lower_path, path_buf);


	if (!ab_path) {
		printk("Error: Failed to get name from path!\n");
		return NULL;
	}

	return ab_path;
}
