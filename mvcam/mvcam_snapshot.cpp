/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#include <windows.h>		// Header File For Windows
#include <gl\gl.h>			// Header File For The OpenGL32 Library
#include <gl\glu.h>			// Header File For The GLu32 Library
#include <math.h>

#include "are_inc.h"
#include "mvcam_snapshot.h"
#include "mvcam_vec.h"

static	HDC			hMemDC;
static	HBITMAP		hBitMap;
static	HGLRC		hMemRC;		// Permanent Rendering Context

static	PIXELFORMATDESCRIPTOR pfd=				// pfd Tells Windows How We Want Things To Be
{
	sizeof(PIXELFORMATDESCRIPTOR),				// Size Of This Pixel Format Descriptor
	1,											// Version Number
	PFD_DRAW_TO_BITMAP |						// Format Must Support Window
	PFD_SUPPORT_OPENGL |						// Format Must Support OpenGL
	PFD_DRAW_TO_WINDOW,
	//PFD_DOUBLEBUFFER,							// Must Support Double Buffering
	PFD_TYPE_RGBA,								// Request An RGBA Format
	16,											// Select Our Color Depth
	0, 0, 0, 0, 0, 0,							// Color Bits Ignored
	0,											// No Alpha Buffer
	0,											// Shift Bit Ignored
	0,											// No Accumulation Buffer
	0, 0, 0, 0,									// Accumulation Bits Ignored
	16,											// 16Bit Z-Buffer (Depth Buffer)  
	0,											// No Stencil Buffer
	0,											// No Auxiliary Buffer
	PFD_MAIN_PLANE,								// Main Drawing Layer
	0,											// Reserved
	0, 0, 0										// Layer Masks Ignored
};

static void save_image_file(wchar_t *filename);
static void save_depth_file(wchar_t *filename, mvcam_sub_t *sub);
static void mvcam_init_gl(mvcam_sub_t *sub);

int mvcam_open(int width, int height, void* draw)
{
	GLuint		PixelFormat;
	HDC  hDC = wglGetCurrentDC();

	mvcam_t *pObj = (mvcam_t*)ARF_Malloc(sizeof(mvcam_t));
	arf_fs_get_current_dir(pObj->config);
	arf_io_strcat_w(pObj->config, L"\\config.txt");
	mvcam_config_read(pObj->config, pObj);
	for(int i=0; i<pObj->num; i++)
	{
		if(pObj->sub_cam[i].isMatUsed)
			mvcam_getLookpos_fromview(&pObj->sub_cam[i]);
	}
	pObj->width = width;
	pObj->height = height;
	pObj->Render_1frame = (mvcam_snapshot_cb)draw;

	hMemDC=CreateCompatibleDC(hDC);
	hBitMap = CreateCompatibleBitmap(hDC, width, height);
	HGDIOBJ hObj = SelectObject(hMemDC, hBitMap);

	PixelFormat=ChoosePixelFormat(hMemDC,&pfd);	// Did Windows Find A Matching Pixel Format?
	SetPixelFormat(hMemDC,PixelFormat,&pfd);		// Are We Able To Set The Pixel Format?

	hMemRC=wglCreateContext(hMemDC);				// Are We Able To Get A Rendering Context?

	return (int)pObj;
}
void mvcam_close(int handle)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	if(hMemDC)
		DeleteDC(hMemDC);
	if(hBitMap)
		DeleteObject(hBitMap);
	if(hMemRC)
		wglDeleteContext(hMemRC);
	if(pObj)
	{
		if(pObj->dirty)
			mvcam_config_write(pObj->config, pObj);
		ARF_Free(pObj);
	}
}
void mvcam_reset_size(int handle)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	GLuint		PixelFormat;
	HDC  hDC = wglGetCurrentDC();
	if(hBitMap)
		DeleteObject(hBitMap);
	if(hMemRC)
		wglDeleteContext(hMemRC);

	hBitMap = CreateCompatibleBitmap(hDC, pObj->width, pObj->height);
	HGDIOBJ hObj = SelectObject(hMemDC, hBitMap);

	PixelFormat=ChoosePixelFormat(hMemDC,&pfd);	// Did Windows Find A Matching Pixel Format?
	SetPixelFormat(hMemDC,PixelFormat,&pfd);		// Are We Able To Set The Pixel Format?

	hMemRC=wglCreateContext(hMemDC);				// Are We Able To Get A Rendering Context?
}
void mvcam_get_size(int handle, int *width, int *height)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	*width = pObj->width;
	*height = pObj->height;
}

void mvcam_snapshot(int handle)
{
	int i;
	wchar_t filename[100], temp[50], infoname[100];
	ARF_Assert(handle!=0, "mvcam_snapshot:handle=0x%x\n",handle);
	HDC  hDC = wglGetCurrentDC();
	HGLRC hRC= wglGetCurrentContext();
	mvcam_t *pObj = (mvcam_t *)handle;

	if(pObj->num<1)
	{
		ARF_Assert(0, "mvcam_snapshot: view point is %d\n", pObj->num);
		return;
	}
	
	ARF_TraceW(L"mvcam_snapshot:%d-%d, path=%s/%d\n",pObj->num, pObj->index, pObj->savepath, pObj->index);
	//output file information, depth MinZ MaxZ
	ARF_Swprintf(infoname, L"%s/%d/info.txt", pObj->savepath,pObj->index);
	int info_fp = arf_fs_open(infoname, AREFS_MODE_CREATE);
	temp[0]=0xfeff;//UCS2
	arf_fs_write(info_fp, temp, 2);

	wglMakeCurrent(hMemDC,hMemRC);					// Try To Activate The Rendering Context
	for(i=0; i<pObj->num; i++)
	{
		mvcam_init_gl(&pObj->sub_cam[i]);
		pObj->Render_1frame();
		glFlush();//force gl to work

		arf_io_strcpy_w(filename, pObj->savepath);
		ARF_Swprintf(temp, L"/%d/p%d.bmp", pObj->index, i);
		arf_io_strcat_w(filename, temp);
		save_image_file(filename);
		arf_io_strcpy_w(filename, pObj->savepath);
		ARF_Swprintf(temp, L"/%d/d%d.bmp", pObj->index, i);
		arf_io_strcat_w(filename, temp);
		save_depth_file(filename, &pObj->sub_cam[i]);
		ARF_Swprintf(temp, L"depth[%d],MinZ=%f,MaxZ=%f\r\n", i,pObj->sub_cam[i].MinZ, pObj->sub_cam[i].MaxZ);
		arf_fs_write(info_fp, temp, arf_io_strlen_w(temp)*sizeof(wchar_t));
	}
	pObj->index++;
	wglMakeCurrent(hDC,hRC);					// Retrieve to The old Rendering Context
	arf_fs_close(info_fp);
}

void mvcam_set_savepath(int handle, wchar_t *path)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	arf_io_strcpy_w(pObj->savepath, path);
	pObj->dirty = 1;
}

void mvcam_get_savepath(int handle, wchar_t *path)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	arf_io_strcpy_w(path, pObj->savepath);
}

void mvcam_add_viewpoint(int handle, mvcam_sub_t *ftLookPos)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	if(pObj->num >= MVCAM_MAX_NUM)
	{
		ARF_Assert(0, "mvcam_add_viewpoint: view point is %d\n", pObj->num);
		return;
	}
	int i=pObj->num;
	pObj->num++;
	if(ftLookPos->isMatUsed)
	{
		mvcam_get_glmatrix(ftLookPos);
		mvcam_getLookpos_fromview(ftLookPos);
	}
	arf_io_memcpy(&pObj->sub_cam[i], ftLookPos, sizeof(pObj->sub_cam[i]));
	pObj->dirty = 1;
}

int mvcam_get_viewpoint(int handle, int index, mvcam_sub_t *ftLookPos)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	if(index >= pObj->num)
	{
		ARF_Assert(0, "mvcam_get_viewpoint: view point is %d\n", pObj->num);
		return pObj->num;
	}
	arf_io_memcpy(ftLookPos, &pObj->sub_cam[index], sizeof(pObj->sub_cam[index]));
	double lx = ftLookPos->ex-ftLookPos->cx;
	double ly = ftLookPos->ey-ftLookPos->cy;
	double lz = ftLookPos->ez-ftLookPos->cz;
	return pObj->num;
}

void mvcam_reset_viewpoint(int handle)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	pObj->num = 0;
	pObj->dirty = 1;
}

void mvcam_default_viewpoint_line(int handle)
{
	const int N = 9; //camera number
	const double fan_angle=60;
	double arc = ARC(fan_angle);
	double Dx = OBJECT_DISTANCE*tan(arc/2);
	double dx = Dx/((N-1)/2);
	mvcam_t *pObj = (mvcam_t *)handle;
	pObj->num = N;
	int width = pObj->width;
	int height = pObj->height;
	for(int i=0; i<N; i++)
	{
		//perspective
		pObj->sub_cam[i].fovy = FOVY_DEGREE;
		pObj->sub_cam[i].aspect = (float)width/(float)height;
		pObj->sub_cam[i].znear = Z_NEAR_VAL;
		pObj->sub_cam[i].zfar = Z_FAR_VAL;
		//lookat: Set camera at the Origin of the world cordinate
		pObj->sub_cam[i].cx = 0; pObj->sub_cam[i].cy = 0; pObj->sub_cam[i].cz = -OBJECT_DISTANCE;
		pObj->sub_cam[i].ux = 0; pObj->sub_cam[i].uy = 1; pObj->sub_cam[i].uz = 0;
		pObj->sub_cam[i].ex = -Dx + i*dx; pObj->sub_cam[i].ey = 0; pObj->sub_cam[i].ez = 0;
		//matrix
		memset(pObj->sub_cam[i].proj_matrix, 0, sizeof(pObj->sub_cam[i].proj_matrix));
		memset(pObj->sub_cam[i].view_matrix, 0, sizeof(pObj->sub_cam[i].view_matrix));
		//other
		pObj->sub_cam[i].isMatUsed = false;
	}
	pObj->dirty = 1;
}
void mvcam_default_viewpoint_line2(int handle)//epi-polar parallel
{
	const int N = 9; //camera number
	const double fan_angle=60;
	double arc = ARC(fan_angle);
	double Dx = OBJECT_DISTANCE*tan(arc/2);
	double dx = Dx/((N-1)/2);
	mvcam_t *pObj = (mvcam_t *)handle;
	pObj->num = N;
	int width = pObj->width;
	int height = pObj->height;
	for(int i=0; i<N; i++)
	{
		//perspective
		pObj->sub_cam[i].fovy = FOVY_DEGREE;
		pObj->sub_cam[i].aspect = (float)width/(float)height;
		pObj->sub_cam[i].znear = Z_NEAR_VAL;
		pObj->sub_cam[i].zfar = Z_FAR_VAL;
		//lookat: Set camera at the Origin of the world cordinate
		pObj->sub_cam[i].ux = 0; pObj->sub_cam[i].uy = 1; pObj->sub_cam[i].uz = 0;
		pObj->sub_cam[i].ex = -Dx + i*dx; pObj->sub_cam[i].ey = 0; pObj->sub_cam[i].ez = 0;
		pObj->sub_cam[i].cx = -Dx + i*dx; pObj->sub_cam[i].cy = 0; pObj->sub_cam[i].cz = -1;
		//matrix
		memset(pObj->sub_cam[i].proj_matrix, 0, sizeof(pObj->sub_cam[i].proj_matrix));
		memset(pObj->sub_cam[i].view_matrix, 0, sizeof(pObj->sub_cam[i].view_matrix));
		//other
		pObj->sub_cam[i].isMatUsed = false;
	}
	pObj->dirty = 1;
}
static void save_image_file(wchar_t *filename)
{
	BITMAP bmpScreen={};
    GetObject(hBitMap,sizeof(BITMAP),&bmpScreen);
	
	BITMAPFILEHEADER   bmfHeader;    
    BITMAPINFOHEADER   bi;
     
    bi.biSize = sizeof(BITMAPINFOHEADER);    
    bi.biWidth = bmpScreen.bmWidth;    
    bi.biHeight = bmpScreen.bmHeight;  
    bi.biPlanes = 1;    
    bi.biBitCount = 32;    
    bi.biCompression = BI_RGB;    
    bi.biSizeImage = 0;  
    bi.biXPelsPerMeter = 0;    
    bi.biYPelsPerMeter = 0;    
    bi.biClrUsed = 0;    
    bi.biClrImportant = 0;

    DWORD dwBmpSize = ((bmpScreen.bmWidth * bi.biBitCount + 31) / 32) * 4 * bmpScreen.bmHeight;

    // Starting with 32-bit Windows, GlobalAlloc and LocalAlloc are implemented as wrapper functions that 
    // call HeapAlloc using a handle to the process's default heap. Therefore, GlobalAlloc and LocalAlloc 
    // have greater overhead than HeapAlloc.
    char *lpbitmap = (char *)ARF_Malloc(dwBmpSize);    

    // Gets the "bits" from the bitmap and copies them into a buffer 
    // which is pointed to by lpbitmap.
    int err = GetDIBits(hMemDC, hBitMap, 0,
        (UINT)bmpScreen.bmHeight,
        lpbitmap,
        (BITMAPINFO *)&bi, DIB_RGB_COLORS);

// A file is created, this is where we will save the screen capture.
	int fp = arf_fs_open(filename, AREFS_MODE_CREATE);
    
    // Add the size of the headers to the size of the bitmap to get the total file size
    DWORD dwSizeofDIB = dwBmpSize + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
 
    //Offset to where the actual bitmap bits start.
    bmfHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + (DWORD)sizeof(BITMAPINFOHEADER); 
    
    //Size of the file
    bmfHeader.bfSize = dwSizeofDIB; 
    
    //bfType must always be BM for Bitmaps
    bmfHeader.bfType = 0x4D42; //BM   
 
    arf_fs_write(fp, (LPSTR)&bmfHeader, sizeof(BITMAPFILEHEADER));
    arf_fs_write(fp, (LPSTR)&bi, sizeof(BITMAPINFOHEADER));
    arf_fs_write(fp, (LPSTR)lpbitmap, dwBmpSize);
    
    //Unlock and Free the DIB from the heap
    ARF_Free(lpbitmap);

    //Close the handle for the file that was created
    arf_fs_close(fp);
}

static void FindDepthMinMax(float *z, int width, int height, mvcam_sub_t *sub)
{
	float min0=Z_FAR_VAL, max0=Z_NEAR_VAL;
	int viewport[4];
	double projection[16];

	//glGetDoublev(GL_MODELVIEW_MATRIX, modelview);//视图矩阵
	double modelview[16] = {
		1,0,0,0,
		0,1,0,0,
		0,0,1,0,
		0,0,0,1
	};//We never use model view
    glGetDoublev(GL_PROJECTION_MATRIX, projection);//投影矩阵
    glGetIntegerv(GL_VIEWPORT, viewport);//视口

	double posX, posY, posZ;
	double eye[3], dep[3], nml[3];
	gluUnProject((double)width/2, (double)height/2, z[width*height/2+width/2], modelview, projection, viewport, &posX, &posY, &posZ);
	vector_set_xyz(eye, sub->ex, sub->ey, sub->ez);
	vector_minus_xyz(nml, eye, posX, posY, posZ);
	vector_normalize(nml, nml);//middle normal line
	for(int i=0; i<height; i++)
		for(int j=0; j<width; j++)
		{
			float val = z[i*width+j];
			gluUnProject((double)j, (double)i, (double)val, modelview, projection, viewport, &posX, &posY, &posZ);
			vector_minus_xyz(dep, eye, posX, posY, posZ);
			double cos_theta = vector_inner_product(nml, dep)/(vector_mod1(dep)*vector_mod1(nml));
			double depth = vector_mod1(dep)*cos_theta;
			z[i*width+j]=(float)depth;
			if(depth<min0)
				min0=depth;
			else if(depth>max0)
				max0=depth;
		}
	sub->MinZ = min0;
	sub->MaxZ = max0;
}

static char DepthMap(float z, float MinZ, float MaxZ)
{
	float depth = (255*((1/z-1/MaxZ)/(1/MinZ-1/MaxZ)));
	char temp = (char)depth;
	if(depth<0.0)
		temp=0;
	else if(depth>255)
		temp=255;
	return temp;
}
static void save_depth_file(wchar_t *filename, mvcam_sub_t *sub)
{
	BITMAP bmpScreen={};
    GetObject(hBitMap,sizeof(BITMAP),&bmpScreen);

	int width = bmpScreen.bmWidth;
	int height = bmpScreen.bmHeight;
	float *fDepthArray = (float*)ARF_Malloc(width*height*sizeof(float));
	memset(fDepthArray, 0, width*height*sizeof(fDepthArray[0]));
	glReadPixels(0,0,width,height,GL_DEPTH_COMPONENT, GL_FLOAT, (GLvoid*)fDepthArray);
	
	BITMAPFILEHEADER   bmfHeader;    
    BITMAPINFOHEADER   bi;
     
    bi.biSize = sizeof(BITMAPINFOHEADER);    
    bi.biWidth = bmpScreen.bmWidth;    
    bi.biHeight = bmpScreen.bmHeight;  
    bi.biPlanes = 1;    
    bi.biBitCount = 32;    
    bi.biCompression = BI_RGB;    
    bi.biSizeImage = 0;  
    bi.biXPelsPerMeter = 0;    
    bi.biYPelsPerMeter = 0;    
    bi.biClrUsed = 0;    
    bi.biClrImportant = 0;

	DWORD dwBmpStride = ((bmpScreen.bmWidth * bi.biBitCount + 31) / 32) * 4;
    DWORD dwBmpSize = ((bmpScreen.bmWidth * bi.biBitCount + 31) / 32) * 4 * bmpScreen.bmHeight;

    // Starting with 32-bit Windows, GlobalAlloc and LocalAlloc are implemented as wrapper functions that 
    // call HeapAlloc using a handle to the process's default heap. Therefore, GlobalAlloc and LocalAlloc 
    // have greater overhead than HeapAlloc.
    char *lpbitmap = (char *)ARF_Malloc(dwBmpSize);    

    // Gets the "bits" from the bitmap and copies them into a buffer 
    // which is pointed to by lpbitmap.
	FindDepthMinMax(fDepthArray, width, height, sub);
	for(int i=0;i<height;i++)
	{
		for(int j=0;j<width;j++)
		{
			char depth = DepthMap(fDepthArray[i*width+j], sub->MinZ, sub->MaxZ);//(1-fDepthArray[i*width+j])*20;
			lpbitmap[i*dwBmpStride+j*4] = depth;
			lpbitmap[i*dwBmpStride+j*4+1] = depth;
			lpbitmap[i*dwBmpStride+j*4+2] = depth;
			lpbitmap[i*dwBmpStride+j*4+3] = 0;
		}
	}

// A file is created, this is where we will save the screen capture.
	int fp = arf_fs_open(filename, AREFS_MODE_CREATE);
    
    // Add the size of the headers to the size of the bitmap to get the total file size
    DWORD dwSizeofDIB = dwBmpSize + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
 
    //Offset to where the actual bitmap bits start.
    bmfHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + (DWORD)sizeof(BITMAPINFOHEADER); 
    
    //Size of the file
    bmfHeader.bfSize = dwSizeofDIB; 
    
    //bfType must always be BM for Bitmaps
    bmfHeader.bfType = 0x4D42; //BM   
 
    arf_fs_write(fp, (LPSTR)&bmfHeader, sizeof(BITMAPFILEHEADER));
    arf_fs_write(fp, (LPSTR)&bi, sizeof(BITMAPINFOHEADER));
    arf_fs_write(fp, (LPSTR)lpbitmap, dwBmpSize);
    
    //Unlock and Free the DIB from the heap
    ARF_Free(lpbitmap);
	ARF_Free(fDepthArray);

    //Close the handle for the file that was created
    arf_fs_close(fp);
}
static void mvcam_init_gl(mvcam_sub_t *sub)
{
	if(!sub)
	{
		ARF_Assert(0, "mvcam_init_gl: sub=0x%x\n", sub);
		return;
	}
	BITMAP bmpScreen={};
    GetObject(hBitMap,sizeof(BITMAP),&bmpScreen);
	int width = bmpScreen.bmWidth;
	int height = bmpScreen.bmHeight;

	glViewport(0,0,width,height);						// Reset The Current Viewport
	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	glLoadIdentity();									// Reset The Projection Matrix

	// Calculate The Aspect Ratio Of The Window
	if(!sub->isMatUsed)
	{
		gluPerspective(sub->fovy, sub->aspect, sub->znear, sub->zfar);
		gluLookAt(sub->ex, sub->ey, sub->ez,
			sub->cx, sub->cy, sub->cz,
			sub->ux, sub->uy, sub->uz);
	}
	else
	{
		glLoadMatrixf(sub->proj_matrix);
		glMultMatrixf(sub->view_matrix);
	}
}
void mvcam_get_config_size(int *width, int *height)
{
	mvcam_t *pObj = (mvcam_t*)ARF_Malloc(sizeof(mvcam_t));

	mvcam_config_read(L"config.txt", pObj);
	if(pObj->width!=0 && pObj->height!=0)
	{
		*width = pObj->width;
		*height = pObj->height;
	}
	ARF_Free(pObj);
}
