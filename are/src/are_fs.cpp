#include "..\inc\are_fs.h"
#include "..\inc\are_io.h"
#include "..\inc\are_chset.h"

#include <stdio.h>
#include <windows.h>

Int32 arf_fs_open(ARE_WStr filename, Int32 mode)
{
	Int16 option[4] = {0};
	switch( mode )
	{
	case AREFS_MODE_READ:
		arf_io_strcpy_w( (ARE_WStr)option, L"rb" );
		break;
    case AREFS_MODE_CREATE:
        arf_io_strcpy_w( (ARE_WStr)option, L"wb" );
		break;
	case AREFS_MODE_WRITE:
		arf_io_strcpy_w( (ARE_WStr)option, L"r+" );
		break;
	case AREFS_MODE_APPEND:
		arf_io_strcpy_w( (ARE_WStr)option, L"ab" );
		break;
	default:
		arf_io_strcpy_w( (ARE_WStr)option, L"rb" );
		break;
	}
	Int32 hFile = (Int32)_wfopen(filename, (ARE_WStr)option);
	if(!hFile)
	{
		if(mode != AREFS_MODE_READ)
		{
			Int32 len = arf_io_strlen_w(filename);
			for(; len>=0; len--)
			{
				if(filename[len] == L'\\' || filename[len] == L'/')
					break;
			}
			Int16 temppath[100] = {0};
			arf_io_strncpy_w((ARE_WStr)temppath, filename, len);
			arf_fs_mkdir((ARE_WStr)temppath);

			hFile = (Int32)_wfopen(filename, (ARE_WStr)option);
		}
	}
	return hFile;
}

void arf_fs_close(Int32 handle)
{
	fclose((FILE*)handle);
}

Int32 arf_fs_read(Int32 handle, void * data, Int32 length)
{
	return (Int32)fread(data, 1, length, (FILE*)handle);
}

Int32 arf_fs_write(Int32 handle, void * data, Int32 length)
{
	return (Int32)fwrite(data, 1, length, (FILE*)handle);
}

ARE_Bool arf_fs_commit(Int32 handle)
{
	return !fflush((FILE*)handle);
}

ARE_Bool arf_fs_seek(Int32 handle, Int32 offset, arefs_seek_e base)
{
	return !fseek((FILE*)handle, (long)offset, (int)base-1);
}

Int32 arf_fs_tell(Int32 handle)
{
	return ftell((FILE*)handle);
}

Int32 arf_fs_is_eof(Int32 handle)
{
	return feof((FILE*)handle);
}

Int32 arf_fs_getsize(Int32 handle)
{
	Int32 fsize = 0;
	Int32 pos = arf_fs_tell(handle);
	arf_fs_seek(handle, 0, ARE_FileBase_end);
	fsize = arf_fs_tell( handle );
	arf_fs_seek(handle, pos, ARE_FileBase_begin);
	return fsize;
}

ARE_Bool arf_fs_delete(ARE_WStr filename)
{
	return DeleteFileW(filename);
}

ARE_Bool arf_fs_rename(ARE_WStr filename, ARE_WStr newname)
{
	return MoveFileW( filename, newname );
}

ARE_Bool arf_fs_mkdir(ARE_WStr dirname)
{
	ARE_Bool created = ARE_TRUE;
	Int32 len = arf_io_strlen_w(dirname);
	Int32 i = 0;
	while(created)
	{
		HANDLE hFind;
		WIN32_FIND_DATAW FindFileData;
		Int32 times = 2;
		if(i>=len)
			break;
		for( ; i<len; i++)
		{
			if(dirname[i] == L'\\' || dirname[i] == L'/')
			{
				times--;
				if(times == 0)
					break;
			}
		}
		Int16 temppath[100] = {0};
		arf_io_strncpy_w((ARE_WStr)temppath, dirname, i);
		hFind = FindFirstFileW((ARE_WStr)temppath, &FindFileData);
		if(hFind == INVALID_HANDLE_VALUE)
			CreateDirectoryW((ARE_WStr)temppath, 0);
		else
		{
			FindClose(hFind);
			if(i == len)
				created = ARE_FALSE;
		}
	}
	return ARE_TRUE;
}

ARE_Bool arf_fs_rmdir(ARE_WStr dirname)
{
	Int8 name[100] = "rmdir ";
	Int8 dirs[100] = {0};
	if( !arf_ch_ucs2_to_utf8( (UInt16*)dirname, 0, (UInt8*)dirs, 100 ) )
		return ARE_FALSE;
	arf_io_strcat((ARE_Str)name, (ARE_Str)dirs);
	arf_io_strcat((ARE_Str)name, " /q/s");

	// in windows system, 0: successfully, 2: The folder isn't exist., 32: failed, some files are exclusived..
	Int32 nRtn = system( (const char*)name );
	if( nRtn == 2 )
		nRtn = 0;
    return nRtn != 0;
}

ARE_Bool arf_fs_set_attributes(ARE_WStr filename, are_fs_attr_t attributes)
{
	//Int32 attr = 0;
	//if( attributes & ARE_FS_ATTR_READ_ONLY )
	//	attr |= FILE_ATTRIBUTE_READONLY;
	//if( attributes & ARE_FS_ATTR_HIDDEN )
	//	attr |= FILE_ATTRIBUTE_HIDDEN;
	//if( attributes & ARE_FS_ATTR_SYSTEM )
	//	attr |= FILE_ATTRIBUTE_SYSTEM;
	//if( attributes & ARE_FS_ATTR_ARCHIVE )
	//	attr |= FILE_ATTRIBUTE_ARCHIVE;

	return SetFileAttributesW( filename, attributes );
}

are_fs_attr_t arf_fs_get_attributes(ARE_WStr filename)
{
	return GetFileAttributesW( filename );
}

Int32 arf_fs_find_first(ARE_WStr pathname, arefs_info_s* info)
{
	WIN32_FIND_DATAW findfiledata;
	Int32 handle = (Int32)FindFirstFileW( pathname, &findfiledata);
	if( handle != (Int32)INVALID_HANDLE_VALUE )
	{
		arf_io_strncpy_w( (ARE_WStr)info->filename, findfiledata.cFileName, MAX_APP_NAME_LEN-1 );
		info->size = findfiledata.nFileSizeLow;
		return handle;
	}
	return 0;
}

ARE_Bool arf_fs_find_next(Int32 handle, arefs_info_s* info)
{
	WIN32_FIND_DATAW findfiledata;
	Int32 ret = (Int32)FindNextFileW( (HANDLE)handle, &findfiledata);
	if( ret )
	{
		arf_io_strncpy_w( (ARE_WStr)info->filename, findfiledata.cFileName, MAX_APP_NAME_LEN-1 );
		info->size = findfiledata.nFileSizeLow;
	}
	return ret;
}

void arf_fs_find_close(Int32 handle)
{
	FindClose((HANDLE)handle);
}

ARE_WStr arf_fs_get_removeable_driver(void)
{
	return L"e:";
}

ARE_WStr arf_fs_get_system_driver(void)
{
	return L"c:";
}

UInt64 arf_fs_get_disk_free_space(ARE_WStr drv_name)
{
	ULARGE_INTEGER nFreeBytesAvailable;
	ULARGE_INTEGER nTotalNumberOfBytes;
	ULARGE_INTEGER nTotalNumberOfFreeBytes;

	Int32 ret = GetDiskFreeSpaceExW( drv_name, &nFreeBytesAvailable, &nTotalNumberOfBytes, &nTotalNumberOfFreeBytes );
	if( !ret )
		return 0;
	return (UInt64)nFreeBytesAvailable.QuadPart;
}

ARE_Bool arf_fs_get_modify_time(ARE_WStr filename, ARE_Date * modify_time)
{
	HANDLE hFile = CreateFileW( filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	if( hFile==INVALID_HANDLE_VALUE )
		return -1;
	
	FILETIME creationTime, lastaccessTime, lastwriteTime;
	Int32 ret = GetFileTime( hFile, &creationTime, &lastaccessTime, &lastwriteTime );
	CloseHandle(hFile);
	
	if( !ret )
		return -1;
	
	SYSTEMTIME systemTime;
	FileTimeToSystemTime( &lastwriteTime, &systemTime );
	modify_time->year = systemTime.wYear;
	modify_time->mon = systemTime.wMonth;
	modify_time->day = systemTime.wDay;
	modify_time->hour = systemTime.wHour;
	modify_time->min = systemTime.wMinute;
	modify_time->sec = systemTime.wSecond;
	return 0;
}

Int32 arf_fs_find_first_ext(ARE_WStr pathname, arefs_info_ext_s * directry)
{
	WIN32_FIND_DATAW findfiledata;
	Int32 handle = (Int32)FindFirstFileExW( pathname, FindExInfoStandard, &findfiledata, FindExSearchNameMatch, 0, 0 );
	if( handle != (Int32)INVALID_HANDLE_VALUE )
	{
		arf_io_strncpy_w( (ARE_WStr)directry->filename, findfiledata.cFileName, MAX_APP_NAME_LEN-1 );
		return handle;
	}
	return 0;
}

ARE_Bool arf_fs_find_next_ext(Int32 handle,  arefs_info_ext_s * directry)
{
	WIN32_FIND_DATAW findfiledata;
	Int32 ret = (Int32)FindNextFileW( (HANDLE)handle, &findfiledata);
	if( ret )
		arf_io_strncpy_w( (ARE_WStr)directry->filename, findfiledata.cFileName, MAX_APP_NAME_LEN-1 );
	return ret;
}

void arf_fs_find_close_ext(Int32 handle)
{
	FindClose((HANDLE)handle);
}

void arf_fs_tmp_filename(ARE_WStr prefix, ARE_WStr filename)
{
	Int16 temp_path[100] = {0};
	GetTempPathW( 100, (LPWSTR)temp_path );
	GetTempFileNameW( (LPCWSTR)temp_path, L"are_", 0, filename);
}
void arf_fs_get_current_dir(wchar_t *path)
{
	GetCurrentDirectoryW(MAX_PATH, (LPWSTR)path);
}
