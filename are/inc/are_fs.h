#ifndef _ARE_FS_H_
#define _ARE_FS_H_

#include "are_typedef.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_APP_NAME_LEN 100
/*
 * 文件属性。
 */
typedef Int8 are_fs_attr_t;
#define ARE_FS_ATTR_READ_ONLY        	0x01
#define ARE_FS_ATTR_HIDDEN           	0x02
#define ARE_FS_ATTR_SYSTEM           	0x04
#define ARE_FS_ATTR_VOLUME          	0x08
#define ARE_FS_ATTR_DIR              	0x10
#define ARE_FS_ATTR_ARCHIVE          	0x20
#define ARE_FS_ATTR_LONGNAME         	0x0F


typedef struct  
{
	Int16	filename[MAX_APP_NAME_LEN];
	Int32	size;
}arefs_info_s;

typedef  struct  
{
   Int16 			filefullname[MAX_APP_NAME_LEN]; /*不带目录的文件名*/
   Int8				filename[8 + 1];                    /*8.3格式文件名字符数组，末尾可能为非'\0'*/
   Int8				extension[3 + 1];                   /*8.3格式文件扩展名字符数组，末尾可能为非'\0'*/
   UInt8			attributes;                    /*文件属性*/
   ARE_Date       create_datetime;               /*文件创建时间*/
   ARE_Date	    modify_datetime;               /*文件修改时间*/
   UInt32           filesize;                      /*文件大小*/
   UInt32           drive;                         /*文件盘符*/
   UInt32           stamp;                         /*时间戳*/
} arefs_info_ext_s;

typedef enum 
{
	ARE_FileBase_begin	= 1,
	ARE_FileBase_curr,
	ARE_FileBase_end,
}arefs_seek_e;

//文件打开模式
#define AREFS_MODE_READ					1 //打开文件使其处于可读状态。
#define AREFS_MODE_WRITE				2 //打开文件使其处于可写状态，如果文件不存在则自动创建之
#define AREFS_MODE_CREATE               3 //创建文件，如果文件存在则覆盖，并让文件处于可写状态。
#define AREFS_MODE_APPEND				8 //打开文件使其处于追加状态，文件中已存在的内容不会被自动清空。

/**
 * 打开文件。
 *
 * @param filename		以UCS2格式编码的文件路径。
 * @param mode			文件打开模式，"rb","wb","ab"
 *						
 * @return				成功打开则返回非零句柄，否则表示失败。
 */
Int32 arf_fs_open(ARE_WStr filename, Int32 mode);

/**
 * 关闭文件。
 *
 * @param handle		要关闭的文件句柄。
 */
void arf_fs_close(Int32 handle);

/**
 * 把文件内容读入内存，系统从文件当前读写指针位置开始读。
 *
 * @param handle		读文件句柄。
 * @param data			要读入的内存地址指针。
 * @param length		要读入的字节数。
 *
 * @return				返回读到的字节数，返回0表示有错误发生或者已经到达文件尾部。
 */
Int32 arf_fs_read(Int32 handle, void * data, Int32 length);

/**
 * 向文件写入数据，系统从文件当前读写诶指针位置开始写。
 *
 * @param handle		被写入文件的句柄。
 * @param data			要写入的数据内存指针。
 * @param length		要写入的字节数。
 * @param written		实际写入的字节数。
 *
 * @return				实际写入的字节数，返回0表示发生错误。
 */
Int32 arf_fs_write(Int32 handle, void * data, Int32 length);

/**
 * 把I/O缓冲中的内容立即刷新至文件中，这个函数用于强制把写入的数据提交到文件中。
 *
 * @param handle		要刷新的文件句柄。
 *
 * @return				返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_commit(Int32 handle);

/**
 * 移动文件读写指针到指定位置。
 * 如果指定位置超过了文件范围，将返回操作失败。
 * 
 *
 * @param handle		文件句柄。
 * @param offset		移动偏移量，以字节为单位。
 * @param base			移动基址，从文件头开始（ARE_FileBase_begin），从当前位置开始（ARE_FileBase_curr），
 *						从文件尾开始（ARE_FileBase_end）。
 *
 * @return				返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_seek(Int32 handle, Int32 offset, arefs_seek_e base);

/**
 * 文件读写指针的当前位置。
 *
 * @param handle		文件句柄。
 *
 * @return			当前文件指针位置，返回负数表示失败。
 */
Int32 arf_fs_tell(Int32 handle);

/**
 * 文件读写指针的当前位置是否已经到文件末尾。
 *
 * @param handle		文件句柄。
 *
 * @return			TRUE=已到末尾， FALSE=未到末尾。
 */
Int32 arf_fs_is_eof(Int32 handle);

/**
 * 获得文件大小，以字节为单位。
 * 
 * @param handle		文件句柄。
 * @param file_size		需要被写入的文件的大小的指针，以字节为单位。
 *
 * @return				文件大小。
 */
Int32 arf_fs_getsize(Int32 handle);

/**
 * 删除文件。
 * 
 * @param filename		以UCS2编码格式的文件路径。
 *
 * @return				返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_delete(ARE_WStr filename);

/**
 * 文件重命名。
 * 
 * @param filename		以UCS2格式编码的原始文件路径。
 * @param newname		以UCS2格式编码的目标文件路径。
 *
 * @return				返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_rename(ARE_WStr filename, ARE_WStr newname);

/**
 * 创建目录。
 *
 * @param dirname		以UCS2格式编码的路径名。
 *
 * @return				返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_mkdir(ARE_WStr dirname);

/**
 * 删除路径。
 *
 * @param dirname		以UCS2格式编码的被删除路径名。
 *
 * @return				返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_rmdir(ARE_WStr dirname);

/**
 * 设置文件属性。
 * 设置的值不能包含ARE_FS_ATTR_VOLUME，ARE_FS_ATTR_DIR，ARE_FS_ATTR_LONGNAME
 * 文件属性的值为或运算的组合值，具体值请参考文件属性的宏定义。
 *
 * @param filename   文件名(带全路径)。
 * @param attributes  文件属性。
 *
 * @return       返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_set_attributes(ARE_WStr filename, are_fs_attr_t attributes);

/**
 * 获取文件属性。
 * 文件属性的值为或运算的组合值，具体值请参考文件属性的宏定义。
 *
 * @param filename  文件名(带全路径)。
 *
 * @return 返回文件属性，负数为失败。
 */
are_fs_attr_t arf_fs_get_attributes(ARE_WStr filename);


/**
 * 查找给定目录下的文件，可以使用*通配符。
 *
 * @param pathname			查找路径。
 * @param info				找到的文件信息。
 *
 * @return					返回零表示失败，否则返回一个查找句柄。
 */
Int32 arf_fs_find_first(ARE_WStr pathname, arefs_info_s* info);

/**
 * 在上一次查找结果中返回下一个文件名。
 *
 * @param handle		arf_fs_find_first返回的句柄。
 * @param info			找到的文件信息。
 *
 * @return				返回真表示找到下一个文件，否则表示查找结束。
 */
ARE_Bool arf_fs_find_next(Int32 handle, arefs_info_s* info);

/**
 * 关闭查找结果集，必须在查找完毕后调用。
 *
 * @param handle		查找句柄。
 */
void arf_fs_find_close(Int32 handle);

/**
 * 获得手机上可移动驱动器的盘符，可移动驱动器一般是TF/MICRO SD卡，手机将其映射
 * 到文件系统中。
 *
 * @return				可移动驱动器的盘符，返回0表示手机没有可移动驱动器。
 */
ARE_WStr arf_fs_get_removeable_driver(void);

/**
 * 获得手机系统盘符，这是使用手机内置FLASH所形成的驱动器，肯定存在但容量有限。
 *
 * @return				系统盘符，返回0表示取系统盘符失败。
 */
ARE_WStr arf_fs_get_system_driver(void);

/**
 * 得到手机文件系统上指定盘符的剩余的文件系统空间，以字节为单位。以下是取得系统盘符的示例代码。
 * 
 * @code
 * Int32 sys_driver = -1;
 * UInt32 sys_driver_size = 0;
 * if ((sys_driver = arf_fs_get_system_driver()) >= 0)
 * {
 *     Int8 driver_str[2] = {0};
 *     
 *     sprintf(driver_str, "%c", (Int8)sys_driver);
 *     sys_driver_size = arf_fs_get_disk_free_space(arf_io_ucs2_string(driver_str));
 * }
 * @endcode
 * @param[in]		drv_name 盘符以数值0结尾。
 * @return 			指定盘符剩余的文件系统空间，单位为字节。如果指定的
 *					盘符不存在则返回0。
 */
UInt64 arf_fs_get_disk_free_space(ARE_WStr drv_name);


/**
 *	取文件修改日期。
 *
 *	@param filename   全路径文件名，UCS2编码
 *	@param modify_time	文件最后修改时间的指针，通过这个指针去返回值
 *
 *	@return 	返回真表示成功，否则为失败。
 */
ARE_Bool arf_fs_get_modify_time(ARE_WStr filename, ARE_Date * modify_time);

/**
 * 查找给定目录下的文件，可以使用*通配符。
 *
 * @param pathname			查找路径。
 * @param direntry			找到的文件的目录信息。
 *
 * @return					返回零表示失败，否则返回一个查找句柄。
 */
Int32 arf_fs_find_first_ext(ARE_WStr pathname, arefs_info_ext_s * directry);

/**
 * 在上一次查找结果中返回下一个文件名。
 *
 * @param handle		arf_fs_find_first_ext返回的句柄。(必须使用arf_fs_find_first_ext返回的句柄，否则可能产生异常)
 * @param direntry	    找到的文件的目录信息。
 *
 * @return				返回真表示找到下一个文件，否则表示查找结束。
 */
ARE_Bool arf_fs_find_next_ext(Int32 handle,  arefs_info_ext_s * directry);


/**
 * 关闭查找结果集，必须在查找完毕后调用。
 *
 * @param handle		查找句柄。
 */
void arf_fs_find_close_ext(Int32 handle);
/**
 * 产生临时文件名称，系统会保证临时文件名的唯一性。
 *
 * @param prefix		附加在临时文件名前的字符串，通常是路径。
 * @param filename		临时文件名，最长为128个字符，包括结尾的\0，
 *						程序员必须保证传入的字符数组有足够的空间
 *						来保存临时文件名。
 */
void arf_fs_tmp_filename(ARE_WStr prefix, ARE_WStr filename);

/**
 * 查找目录中第一个文件，指定后缀名, "rm|mp4|3gp"
 */
ARE_Bool arf_fs_list_first(ARE_WStr pathname, ARE_WStr ext, ARE_WStr result);
/**
 * 查找目录中最后一个文件，指定后缀名, "rm|mp4|3gp"
 */
ARE_Bool arf_fs_list_last(ARE_WStr pathname, ARE_WStr ext, ARE_WStr result);
/**
 * 查找当前文件后一个文件，指定后缀名, "rm|mp4|3gp"
 */
ARE_Bool arf_fs_list_next(ARE_WStr current, ARE_WStr ext, ARE_WStr result);
/**
 * 查找当前文件前一个文件，指定后缀名, "rm|mp4|3gp"
 */
ARE_Bool arf_fs_list_prev(ARE_WStr current, ARE_WStr ext, ARE_WStr result);

/*
 * 获得当前路径
*/
void arf_fs_get_current_dir(wchar_t *path);

#ifdef __cplusplus
}
#endif

#endif
