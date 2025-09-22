#ifndef _ARE_CHSET_H_
#define _ARE_CHSET_H_

#include "are_typedef.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 把UCS2格式的字符串转换为UTF8编码格式的字符串。
 *
 * @param ucs2DataP		ucs2字符串。
 * @param ucs2CharCnt	ucs2字符串长度(字符数)，可为0
 * @param utf8DataP		存放转换结果utf-8字符串。
 * @param utf8Len		utf-8字符串长度，空字符串可为0
 *
 * @return				消耗的源数据字符数。
 */
Int32 arf_ch_ucs2_to_utf8(UInt16* ucs2DataP, Int32 ucs2CharCnt, UInt8* utf8DataP, Int32 uft8Len);

/**
 * 把UTF8格式的字符串转换为UCS2编码格式。
 *
 * @param utf8DataP		utf-8字符串。
 * @param utf8Len		utf-8字符串长度（字节数），可为0
 * @param ucs2DataP		存放转换结果ucs2的字符串。
 * @param ucs2CharCnt	目标串的最大长度，字节数
 *
 * @return				消耗的源数据字节数。
 */
Int32  arf_ch_utf8_to_ucs2(UInt8* utf8DataP, Int32 utf8Len, UInt16* ucs2DataP, Int32 ucs2CharCnt);
/**
 * 把任意格式的文本文件转换为UCS2编码格式的文本文件。
 *
 * @return				返回ARE_TRUE表示转换成功，否则为失败。
 */
ARE_Bool arf_ch_save_as_ucs2_file(ARE_WStr fname_src, ARE_WStr fname_ucs2);

#ifdef __cplusplus
}
#endif

#endif

