#include "..\inc\are_inc.h"

#define STR_AT(RAW,n) (void*)(((UInt8*)RAW)+((n)<<1))
#define CHR_AT(RAW,n) (*(UInt16*)STR_AT(RAW,n))

static Int32 are_chset_ucs2_to_utf8_len(UInt16 ucs2)
{
    if (ucs2 < (UInt16) 0x80)
    {
        return 1;
    }
    else if (ucs2 < (UInt16) 0x800)
    {
        return 2;
    }
    else
    {
        return 3;
    }
}
static Int32 are_chset_ucs2_to_utf8(UInt8 *utf8, UInt16 ucs2)
{
    Int32 count = are_chset_ucs2_to_utf8_len(ucs2);

    switch (count)
    {
        case 3:
            utf8[2] = 0x80 | (ucs2 & 0x3f);
            ucs2 = ucs2 >> 6;
            ucs2 |= 0x800;
        case 2:
            utf8[1] = 0x80 | (ucs2 & 0x3f);
            ucs2 = ucs2 >> 6;
            ucs2 |= 0xc0;
        case 1:
            utf8[0] = (UInt8) ucs2;
    }
    return count;
}


Int32 arf_ch_ucs2_to_utf8(UInt16* ucs2DataP, Int32 ucs2CharCnt, UInt8* utf8DataP, Int32 uft8Len)
{
    UInt8 *src = (UInt8*)ucs2DataP;
	Int32 pos = 0, tmp = 0;
	if(!ucs2CharCnt)
		ucs2CharCnt = arf_io_strlen_w((ARE_WStr)ucs2DataP);


	while (src && (src[0] || src[1]) && tmp < ucs2CharCnt)
	{
		if (pos + are_chset_ucs2_to_utf8_len(CHR_AT(src, 0)) >= uft8Len)      /* leave space of '\0' */
		{
			break;
		}

		pos += are_chset_ucs2_to_utf8(utf8DataP + pos, CHR_AT(src, 0));
		src += 2;
		tmp += 1;
		if (pos >= uft8Len - 1)
		{
			break;
		}
	}
	if (pos >= uft8Len)
	{
		utf8DataP[uft8Len - 1] = 0;
	}
	else
	{
		utf8DataP[pos] = 0;
	}
	return tmp;
}
#define SET_CHR_AT(RAW, n, value) {                                   \
                              UInt8 *_p = (UInt8*)STR_AT((RAW), (n));     \
                              UInt16 v= (UInt16) (value);             \
                              _p[0] = (UInt8) (v & 0xff);             \
                              _p[1] = (UInt8) (v >> 8);               \
                           } 
static const UInt8 g_cheset_utf8_bytes_per_char[16] = 
{
    1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 2, 2, 3, 4  /* we don't support UCS4 */
};

static Int32 are_chset_utf8_to_ucs2(UInt8 *dest, UInt8 *utf8)
{
    UInt8 c = utf8[0];
    Int32 count = g_cheset_utf8_bytes_per_char[c >> 4];
    UInt16 ucs2 = 0xFFFF;   /* invalid character */

    switch (count)
    {
        case 1:
            ucs2 = (UInt16) c;
            break;
        case 2:
            if (utf8[1])
            {
                ucs2 = ((UInt16) (c & 0x1f) << 6) | (UInt16) (utf8[1] ^ 0x80);
            }
            break;
        case 3:
            if (utf8[1] && utf8[2])
            {
                ucs2 = ((UInt16) (c & 0x0f) << 12)
                    | ((UInt16) (utf8[1] ^ 0x80) << 6) | (UInt16) (utf8[2] ^ 0x80);
            }
            break;
        case 4:
            break;
        default:
            count = 1;   /* the character cannot be converted, return 1 means always consume 1 byte */
            break;
    }
    SET_CHR_AT(dest, 0, ucs2);
    return count;
}

Int32 arf_ch_utf8_to_ucs2(UInt8* utf8DataP, Int32 utf8Len, UInt16* ucs2DataP, Int32 ucs2CharCnt)
{
	Int32 tmp;
    UInt8 *dest = (UInt8*)ucs2DataP;
    Int32 pos = 0;
    Int32 cnt;
	if(!utf8Len)
		utf8Len = arf_io_strlen((ARE_Str)utf8DataP);

    if (utf8Len >= 3 && (utf8DataP[0] == 0xEF && utf8DataP[1] == 0xBB && utf8DataP[2] == 0xBF))//if ALLOW_BOM
    {
        utf8DataP += 3;
        utf8Len -= 3;
    }
    ucs2CharCnt -= (ucs2CharCnt % 2);
    tmp = 0;

    if (ucs2CharCnt < 2)
    {
        ARF_Assert(0, "arf_ch_utf8_to_ucs2\n");    /* dest wont be NULL-terminated */
        return 0;
    }

    while (*utf8DataP && pos < ucs2CharCnt - 2 && tmp < utf8Len)
    {
        cnt = are_chset_utf8_to_ucs2(dest + pos, utf8DataP);
        if(tmp > utf8Len - cnt)
		{
			break;
		}
        if (
             tmp >= (Int32)(utf8Len - cnt) &&
             (*(dest + pos) == 0xFF && *(dest + pos + 1) == 0xFF) &&
            !(*utf8DataP == 0xEF && *(utf8DataP+1) == 0xBF && *(utf8DataP+2) == 0xBF)
            )
        {
            /* 
             * If src isn't 0xEF, 0xBF, 0xBF and its remain length is not enough but dest is 0xFFFF, we will abort the process.
             * dest data is invalid character because src data is not enough to convert 
             */
            break;
        }
        if (cnt == 0)   /* abnormal case */
        {
            break;
        }        
        else    /* normal case */
        {
            utf8DataP += cnt;
            pos += 2;
			tmp += cnt;
        }
    }
    dest[pos] = 0;
    dest[pos + 1] = 0;
	return tmp;
}
ARE_Bool arf_ch_save_as_ucs2_file(ARE_WStr fname_src, ARE_WStr fname_ucs2)
{
#define SRC_BUF_SIZE 100
#define DST_BUF_SIZE 300
	Int32 n, code_page;
	Int32 fp1, fp2;
	UInt8 src[SRC_BUF_SIZE];
	UInt16 dst[DST_BUF_SIZE];
	fp1 = arf_fs_open(fname_src, AREFS_MODE_READ);
	if(!fp1)
		return ARE_FALSE;
	n = arf_fs_read(fp1, src, 3);
	if(n<3)
	{
		arf_fs_close(fp1);
		return ARE_FALSE;
	}
	if(src[0]==0xff && src[1]==0xfe)//UCS2
	{
		ARF_Trace("file format: ucs2\n");
		arf_fs_close(fp1);
		arf_fs_rename(fname_src, fname_ucs2);
		return ARE_TRUE;
	}
	else if(src[0]==0xfe && src[1]==0xff)//UCS2 big endian
	{
		ARF_Trace("file format: ucs2-big\n");
		fp2 = arf_fs_open(fname_ucs2, AREFS_MODE_CREATE);
		arf_fs_write(fp2, &src[1], 1);
		arf_fs_write(fp2, &src[0], 1);
		arf_fs_seek(fp1, 2, ARE_FileBase_begin);
		while((n=arf_fs_read(fp1, (void*)dst, sizeof(dst))) > 0)
		{
			UInt8 *dst8 = (UInt8*)dst;
			for(Int32 i=0; i<n; i+=2)
			{
				UInt8 tmp8 = dst8[i];
				dst8[i] = dst8[i+1];
				dst8[i+1] = tmp8;
			}
			arf_fs_write(fp2, dst, n);
		}
		arf_fs_close(fp1);
		arf_fs_close(fp2);
		arf_fs_delete(fname_src);
		return ARE_TRUE;
	}
	else if(src[0]==0xef && src[1]==0xbb && src[2]==0xbf)//utf8
	{
		ARF_Trace("file format: utf8\n");
	}
	else if(src[0]==0x20 && src[1]==0x20 && src[2]==0x20)//cmwap网关可能会转换utf8头
	{
		ARF_Trace("file format: 20-20-20, cmwap changed utf8 header\n");
	}
	else //ansi
	{//不支持ansi
		ARF_Assert(0, "arf_ch_save_as_ucs2_file: ansi-unsupported.\n");
		arf_fs_close(fp1);
		return ARE_FALSE;
	}
			
	fp2 = arf_fs_open(fname_ucs2, AREFS_MODE_CREATE);
	src[0] = 0xff; src[1] = 0xfe;
	arf_fs_write(fp2, src, 2);
	Int32 ret = 0, cnt = 0;
	while((n=arf_fs_read(fp1, (void*)(src+ret), sizeof(src)-ret)) > 0)
	{
		Int32 input = n+ret;
		ret = arf_ch_utf8_to_ucs2(src, input, dst, sizeof(dst));
		cnt = arf_io_strlen_w((ARE_WStr)dst);
		arf_fs_write(fp2, dst, (cnt)*2);
		ret = input-ret;
		if(ret>0)
		{
			arf_io_memmove(src, src+input-ret, ret);
		}
	}
	arf_fs_close(fp1);
	arf_fs_close(fp2);
	arf_fs_delete(fname_src);
	return ARE_TRUE;
}
