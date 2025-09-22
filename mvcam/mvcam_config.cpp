/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#include <windows.h>		// Header File For Windows
#include "are_inc.h"
#include "mvcam_snapshot.h"

static int read_line(int fp, wchar_t *line, int size)
{
	int i = 0;
	while(1)
	{
		if(arf_fs_read(fp, line+i, 2)<=0)
		{//when reach at end of file
			line[i] = 0;
			break;
		}
		i++;
		if(i>=size)
		{
			ARF_Assert(0, "read_line over-range\n");
			break;
		}
		if(i>=2 && line[i-2]=='\r' && line[i-1]=='\n')
		{
			line[i] = 0;
			break;
		}
		if(line[i-1]=='#')//comment
		{
			line[i-1] = 0;
		}
	}
	return i;
}

void mvcam_config_read(wchar_t *filename, mvcam_t *info)
{
	wchar_t line[500];
	info->num=0;
	info->index=0;
	info->dirty=0;
	int fp = arf_fs_open(filename, AREFS_MODE_READ);
	if(!fp)
	{
		arf_fs_get_current_dir(line);
		arf_io_strcpy_w(info->savepath, line);
		info->num=0;
		return;
	}
	arf_fs_read(fp, line, 2);
	if(line[0]!=0xfeff)//UCS2 flag
	{
		ARF_AssertW(0, L"mvcam_config_read:file %s is not UCS2 format.\n", filename);
		arf_fs_close(fp);
		arf_fs_get_current_dir(line);
		arf_io_strcpy_w(info->savepath, line);
		info->num=0;
		return;
	}
	while(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))
	{
		if(0<=arf_io_str_find_w(line, L"savepath"))
		{
			int d1=arf_io_str_find_w(line, L"'")+1;
			int d2=arf_io_str_find_w(line+d1, L"'");
			arf_io_strncpy_w(info->savepath, line+d1, d2);
		}
		else if(0<=arf_io_str_find_w(line, L"width"))
		{
			ARF_Swscanf(line, L"width=%d, height=%d", &info->width, &info->height); 
		}
		else if(0<=arf_io_str_find_w(line, L"camera"))
		{
			int n=info->num;
			info->sub_cam[n].isMatUsed = false;
			info->num++;
		}
		else if(0<=arf_io_str_find_w(line, L"perspect"))
		{
			int n = info->num-1;
			int d0=arf_io_str_find_w(line, L"(");
			info->sub_cam[n].isMatUsed = false;
			ARF_Swscanf(line+d0, 
				L"(%f, %f, %f, %f)", 
				&info->sub_cam[n].fovy, 
				&info->sub_cam[n].aspect,
				&info->sub_cam[n].znear,
				&info->sub_cam[n].zfar);
		}
		else if(0<=arf_io_str_find_w(line, L"lookat"))
		{
			int n = info->num-1;
			int d0=arf_io_str_find_w(line, L"(");
			info->sub_cam[n].isMatUsed = false;
			ARF_Swscanf(line+d0, 
				L"(%f, %f, %f, %f, %f, %f, %f, %f, %f)", 
				&info->sub_cam[n].ex, 
				&info->sub_cam[n].ey,
				&info->sub_cam[n].ez,
				&info->sub_cam[n].cx, 
				&info->sub_cam[n].cy,
				&info->sub_cam[n].cz,
				&info->sub_cam[n].ux, 
				&info->sub_cam[n].uy,
				&info->sub_cam[n].uz);
		}
		else if(0<=arf_io_str_find_w(line, L"proj_matrix"))
		{
			int n = info->num-1;
			info->sub_cam[n].isMatUsed = true;
			float *matrix = info->sub_cam[n].proj_matrix;
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[0], &matrix[4], &matrix[8], &matrix[12]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[1], &matrix[5], &matrix[9], &matrix[13]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[2], &matrix[6], &matrix[10], &matrix[14]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[3], &matrix[7], &matrix[11], &matrix[15]);
		}
		else if(0<=arf_io_str_find_w(line, L"view_matrix"))
		{
			int n = info->num-1;
			info->sub_cam[n].isMatUsed = true;
			float *matrix = info->sub_cam[n].view_matrix;
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[0], &matrix[4], &matrix[8], &matrix[12]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[1], &matrix[5], &matrix[9], &matrix[13]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[2], &matrix[6], &matrix[10], &matrix[14]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[3], &matrix[7], &matrix[11], &matrix[15]);
		}
		else
		{
			ARF_Assert(0, "mvcam_config_read: can't process %s\n", line);
		}
	}
	arf_fs_close(fp);
}

void mvcam_config_write(wchar_t *filename, mvcam_t *info)
{
	int i;
	int fp = arf_fs_open(filename, AREFS_MODE_CREATE);
	wchar_t line[500];
	line[0]=0xfeff;//UCS2
	arf_fs_write(fp, line, 2);
	ARF_Swprintf(line, L"savepath='%s'\r\n", info->savepath);
	arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
	ARF_Swprintf(line, L"width=%d, height=%d\r\n", info->width, info->height);
	arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
	for(i=0; i<info->num; i++)
	{
		ARF_Swprintf(line, L"camera[%d]\r\n", i);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		
		ARF_Swprintf(line, L"perspect=(%f, %f, %f, %f)\r\n",
			info->sub_cam[i].fovy,
			info->sub_cam[i].aspect,
			info->sub_cam[i].znear,
			info->sub_cam[i].zfar);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"lookat=(%f, %f, %f, %f, %f, %f, %f, %f, %f)\r\n", 
			info->sub_cam[i].ex,
			info->sub_cam[i].ey,
			info->sub_cam[i].ez,
			info->sub_cam[i].cx,
			info->sub_cam[i].cy,
			info->sub_cam[i].cz,
			info->sub_cam[i].ux,
			info->sub_cam[i].uy,
			info->sub_cam[i].uz);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		
		if(info->sub_cam[i].isMatUsed)
		{
			float *matrix;
			//projection matrix
			matrix = info->sub_cam[i].proj_matrix;
			arf_io_strcpy_w(line, L"proj_matrix=\r\n");
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[0], matrix[4], matrix[8], matrix[12]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[1], matrix[5], matrix[9], matrix[13]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[2], matrix[6], matrix[10], matrix[14]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[3], matrix[7], matrix[11], matrix[15]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			//model-view matrix
			matrix = info->sub_cam[i].view_matrix;
			arf_io_strcpy_w(line, L"view_matrix=\r\n");
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[0], matrix[4], matrix[8], matrix[12]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[1], matrix[5], matrix[9], matrix[13]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[2], matrix[6], matrix[10], matrix[14]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
			ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
				matrix[3], matrix[7], matrix[11], matrix[15]);
			arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		}
	}
	arf_fs_close(fp);
}
bool mvcam_param_read(wchar_t *filename, mvcam_t *info)
{
	wchar_t line[500];
	info->num=0;
	info->index=0;
	int fp = arf_fs_open(filename, AREFS_MODE_READ);
	if(!fp)
	{
		return false;
	}
	arf_fs_read(fp, line, 2);
	if(line[0]!=0xfeff)//UCS2 flag
	{
		ARF_AssertW(0, L"mvcam_param_read:file %s is not UCS2 format.\n", filename);
		arf_fs_close(fp);
		return false;
	}
	while(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))
	{
		if(0<=arf_io_str_find_w(line, L"param matrix"))
		{
			int d1=arf_io_str_find_w(line, L"W=");
			int d2=arf_io_str_find_w(line, L"H=");
			ARF_Swscanf(line+d1, L"W=%d", &info->width);
			ARF_Swscanf(line+d2, L"H=%d", &info->height);
		}
		else if(0<=arf_io_str_find_w(line, L"camera"))
		{
			info->num++;
		}
		else if(0<=arf_io_str_find_w(line, L"intrinsic_matrix"))
		{
			int n=info->num-1;
			float *matrix = info->sub_cam[n].intrinsic_matrix;
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))
				ARF_Swscanf(line, L"%f %f %f", &matrix[0], &matrix[3], &matrix[6]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))
				ARF_Swscanf(line, L"%f %f %f", &matrix[1], &matrix[4], &matrix[7]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))
				ARF_Swscanf(line, L"%f %f %f", &matrix[2], &matrix[5], &matrix[8]);
		}
		else if(0<=arf_io_str_find_w(line, L"extrinsic_matrix"))
		{
			int n=info->num-1;
			float *matrix = info->sub_cam[n].extrinsic_matrix;
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[0], &matrix[3], &matrix[6], &matrix[9]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[1], &matrix[4], &matrix[7], &matrix[10]);
			if(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))					   
				ARF_Swscanf(line, L"%f %f %f %f", &matrix[2], &matrix[5], &matrix[8], &matrix[11]);
		}
	}
	return true;
}

void mvcam_param_write(wchar_t *filename, mvcam_t *info)
{
	int i;
	int fp = arf_fs_open(filename, AREFS_MODE_CREATE);
	wchar_t line[500];
	line[0]=0xfeff;//UCS2
	arf_fs_write(fp, line, 2);
	ARF_Swprintf(line, L"param matrix: W=%d, H=%d\r\n", info->width, info->height);
	arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
	for(i=0; i<info->num; i++)
	{
		float *intrinsic_matrix = info->sub_cam[i].intrinsic_matrix;
		float *extrinsic_matrix = info->sub_cam[i].extrinsic_matrix;
		float *rotate_vector = info->sub_cam[i].rotate;
		float *translate_vector = info->sub_cam[i].shift;
		ARF_Swprintf(line, L"camera[%d]\r\n", i);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		//intrinsic_matrix
		arf_io_strcpy_w(line, L"intrinsic_matrix=\r\n");
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"\t\t%f %f %f\r\n",
			intrinsic_matrix[0], intrinsic_matrix[3], intrinsic_matrix[6]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"\t\t%f %f %f\r\n",
			intrinsic_matrix[1], intrinsic_matrix[4], intrinsic_matrix[7]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"\t\t%f %f %f\r\n",
			intrinsic_matrix[2], intrinsic_matrix[5], intrinsic_matrix[8]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		//extrinsic_matrix
		arf_io_strcpy_w(line, L"extrinsic_matrix=\r\n");
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
			extrinsic_matrix[0], extrinsic_matrix[3], extrinsic_matrix[6], extrinsic_matrix[9]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
			extrinsic_matrix[1], extrinsic_matrix[4], extrinsic_matrix[7], extrinsic_matrix[10]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"\t\t%f %f %f %f\r\n",
			extrinsic_matrix[2], extrinsic_matrix[5], extrinsic_matrix[8], extrinsic_matrix[11]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		//rotate translate vector
		ARF_Swprintf(line, L"rotate_vector=[%f %f %f]\r\n",rotate_vector[0], rotate_vector[1], rotate_vector[2]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
		ARF_Swprintf(line, L"translate_vector=[%f %f %f]\r\n",translate_vector[0], translate_vector[1], translate_vector[2]);
		arf_fs_write(fp, line, arf_io_strlen_w(line)*sizeof(wchar_t));
	}
	arf_fs_close(fp);
}

bool mvcam_scn_read(wchar_t *filename, mvcon_scene_t *scene)
{
	wchar_t line[500], *line0;
	memset(scene, 0, sizeof(mvcon_scene_t));
	int fp = arf_fs_open(filename, AREFS_MODE_READ);
	if(!fp)
	{
		return false;
	}
	arf_fs_read(fp, line, 2);
	if(line[0]!=0xfeff)//UCS2 flag
	{
		ARF_AssertW(0, L"mvcam_param_read:file %s is not UCS2 format.\n", filename);
		arf_fs_close(fp);
		return false;
	}
	scene->num = 0;
	float pixelpcm = 0.1f;
	int n = 0, d0;
	while(read_line(fp, line, sizeof(line)/sizeof(wchar_t)))
	{
		if(0<=arf_io_str_find_w(line, L"pixelpercm"))
		{
			int d1=arf_io_str_find_w(line, L"(");
			ARF_Swscanf(line+d1, L"(%f)",	&pixelpcm);
		}
		if(0<=arf_io_str_find_w(line, L".3dl")) //one model
		{
			n = scene->num;
			if(n >= MVCON_SCENE_SIZE)
			{
				ARF_Assert(0, "mvcam_scn_read: overflow, num=%d\n", n);
				break;
			}
			ARF_Swscanf(line, L"%s", scene->model[n]);
			scene->num++;
		}
		if(0<=(d0=arf_io_str_find_w(line, L"pos")))
		{
			line0 = line+d0;
			int d1=arf_io_str_find_w(line0, L"(");
			int d2=arf_io_str_find_w(line0, L")");
			float left,bottom,back,width,height,longz;
			ARF_Swscanf(line0+d1, L"(%f %f %f %f %f %f)",
				&back,
				&left,
				&bottom,
				&longz,
				&width,
				&height);

			scene->cubic[n].left	= pixelpcm*left;
			scene->cubic[n].bottom	= pixelpcm*bottom;
			scene->cubic[n].back	= pixelpcm*back;
			scene->cubic[n].width	= pixelpcm*width;
			scene->cubic[n].height	= pixelpcm*height;
			scene->cubic[n].longz	= pixelpcm*longz;
		}
		if(0<=(d0=arf_io_str_find_w(line, L"angle")))
		{
			line0 = line+d0;
			int d1=arf_io_str_find_w(line0, L"(");
			int d2=arf_io_str_find_w(line0, L")");
			ARF_Swscanf(line0+d1, L"(%f %f %f)",
				&scene->angle[n][0],
				&scene->angle[n][1],
				&scene->angle[n][2]);
		}
		if(0<=(d0=arf_io_str_find_w(line, L"rotate")))
		{
			line0 = line+d0;
			int d1=arf_io_str_find_w(line0, L"(");
			int d2=arf_io_str_find_w(line0, L")");
			ARF_Swscanf(line0+d1, L"(%f %f %f)",
				&scene->speed_rot[n][0],
				&scene->speed_rot[n][1],
				&scene->speed_rot[n][2]);
		}
	}
	arf_fs_close(fp);
	return true;
}
