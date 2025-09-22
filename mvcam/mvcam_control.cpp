/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#include <windows.h>		// Header File For Windows
#include <gl\gl.h>			// Header File For The OpenGL32 Library
#include <gl\glu.h>			// Header File For The GLu32 Library
#include <Shlobj.h>

#include "resource.h"
#include "are_inc.h"
#include "math.h"
#include "are_inc.h"
#include "mvcam_vec.h"
#include "mvcam_snapshot.h"
#include "mvcam_control.h"

#define MAX_MODEL		100

static mvcam_sub_t ftLookPos = {};
static int SelectPath(HWND hWnd, wchar_t *pBuffer);
static int SelectFile(HWND hWnd, bool bOpen, wchar_t *pBuffer, wchar_t *ext);
static void mvcon_set_matrix(int dir, float delta);
static void mvcon_set_lookat(int dir, double delta);

static mvcon_model_t mvLoadModel_list[MAX_MODEL] = {};
static int model_num=0;

extern void ResetGLWindow(int width, int height);
extern void ShowGLScene(void);

LRESULT CALLBACK	About(HWND, UINT, WPARAM, LPARAM);

void mvcon_set_perspective(float fovy, float aspect, float znear, float zfar)
{
	ftLookPos.fovy = fovy;
	ftLookPos.aspect = aspect;
	ftLookPos.znear = znear;
	ftLookPos.zfar = zfar;
}

void mvcon_set_view_angle(int dir)
{
	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	glLoadIdentity();									// Reset The Projection Matrix

	if(dir == LOOK_RESET)
	{
		gluPerspective(ftLookPos.fovy, ftLookPos.aspect, ftLookPos.znear, ftLookPos.zfar);

		//Set camera at the Origin of the world cordinate
		ftLookPos.ex = 0; ftLookPos.ey = 0; ftLookPos.ez = 0;
		ftLookPos.cx = 0; ftLookPos.cy = 0; ftLookPos.cz = -1;
		ftLookPos.ux = 0; ftLookPos.uy = 1; ftLookPos.uz = 0;
		ftLookPos.isMatUsed = false;
		gluLookAt(ftLookPos.ex,ftLookPos.ey,ftLookPos.ez,
			ftLookPos.cx, ftLookPos.cy, ftLookPos.cz,
			ftLookPos.ux, ftLookPos.uy, ftLookPos.uz);
	}
	else if(dir == LOOK_RELOAD)
	{
		if(!ftLookPos.isMatUsed)
		{
			gluPerspective(ftLookPos.fovy, ftLookPos.aspect, ftLookPos.znear, ftLookPos.zfar);
			gluLookAt(ftLookPos.ex,ftLookPos.ey,ftLookPos.ez,
				ftLookPos.cx, ftLookPos.cy, ftLookPos.cz,
				ftLookPos.ux, ftLookPos.uy, ftLookPos.uz);
		}
		else
		{
			glLoadMatrixf(ftLookPos.proj_matrix);
			glMultMatrixf(ftLookPos.view_matrix);
		}
	}
	else if(dir == LOOK_UNCHANGED)
	{
		if(!ftLookPos.isMatUsed)
		{
			gluPerspective(ftLookPos.fovy, ftLookPos.aspect, ftLookPos.znear, ftLookPos.zfar);
			gluLookAt(ftLookPos.ex,ftLookPos.ey,ftLookPos.ez,
				ftLookPos.cx, ftLookPos.cy, ftLookPos.cz,
				ftLookPos.ux, ftLookPos.uy, ftLookPos.uz);
		}
		else
		{
			glLoadMatrixf(ftLookPos.proj_matrix);
			glMultMatrixf(ftLookPos.view_matrix);
		}
	}
}

void mvcon_change_view(int dir, float delta)
{
	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	if(ftLookPos.isMatUsed)
	{
		mvcon_set_matrix(dir, delta);
	}
	else
	{
		glLoadIdentity();									// Reset The Projection Matrix
		gluPerspective(ftLookPos.fovy, ftLookPos.aspect, ftLookPos.znear, ftLookPos.zfar);
		mvcon_set_lookat(dir, delta);
	}
}

static void mvcon_set_matrix(int dir, float delta)
{
	float x0=0,y0=0,z0=0;
	float x=0,y=0,z=0;
	switch(dir)
	{
	case LOOK_ROTATE_X: y0 = 1;		break;
	case LOOK_ROTATE_Y:	x0 = -1;	break;
	case LOOK_ROTATE_Z:	z0 = 1;		break;
	case LOOK_MOVE_X:	x = -delta;	break;
	case LOOK_MOVE_Y:	y = -delta;	break;
	case LOOK_MOVE_Z:	z = -delta;	break;
	}
	glRotatef(delta, x0,y0,z0);
	glTranslatef(x,y,z);
}

static void mvcon_set_lookat(int dir, double delta)
{
	double anglex=0, angley=0, anglez=0; // view angle
	double shiftx=0, shifty=0, shiftz=0; //position move
	switch(dir)
	{
	case LOOK_ROTATE_X: anglex = delta;	break;
	case LOOK_ROTATE_Y: angley = delta;	break;
	case LOOK_ROTATE_Z: anglez = delta;	break;
	case LOOK_MOVE_X:	shiftx = delta;	break;
	case LOOK_MOVE_Y:	shifty = delta;	break;
	case LOOK_MOVE_Z:	shiftz = delta;	break;
	}
	double arcx = ARC(anglex);//horizontal
	double arcy = ARC(angley);//vertical
	double arcz = ARC(anglez);//rotation
	// 3 Normal Line
	double norm_hr[3], norm_up[3], norm_dp[3];

	//initialize eye position and object center
	double cnt_vec[3],eye_pos[3],cnt_pos[3];
	vector_set_xyz(eye_pos, ftLookPos.ex, ftLookPos.ey, ftLookPos.ez);
	vector_set_xyz(cnt_pos, ftLookPos.cx, ftLookPos.cy, ftLookPos.cz);
	vector_minus_vector(cnt_vec, cnt_pos, eye_pos);
	vector_normalize(cnt_vec, cnt_vec);
	//initialize 3 normal vector
	vector_set_xyz(norm_up, ftLookPos.ux, ftLookPos.uy, ftLookPos.uz);
	vector_scale(norm_dp, cnt_vec, -1);
	vector_normal_line(norm_hr, norm_up, norm_dp);
	//calculate eye position
	double temp[3];
	//rotate by Y-axis
	vector_scale(temp, norm_hr, tan(arcx));
	vector_add_vector(cnt_vec, cnt_vec, temp);
	//rotate by X-axis
	vector_scale(temp, norm_up, tan(arcy));
	vector_add_vector(cnt_vec, cnt_vec, temp);
	//re-calculate cnt_vec, cnt_pos
	vector_normalize(cnt_vec, cnt_vec);
	vector_add_vector(cnt_pos, eye_pos, cnt_vec);
	//rotate by Z-axix
	vector_scale(temp, norm_hr, tan(arcz));
	vector_add_vector(norm_up, norm_up, temp);
	//re-calculate 3 normal-line
	vector_normal_line(norm_hr, norm_up, norm_dp);
	vector_normal_line(norm_up, norm_dp, norm_hr);
	//re-calculate cnt_pos, as position shift
	vector_scale(temp, norm_hr, shiftx);
	vector_add_vector(cnt_pos, cnt_pos, temp);
	vector_add_vector(eye_pos, eye_pos, temp);
	vector_scale(temp, norm_up, shifty);
	vector_add_vector(cnt_pos, cnt_pos, temp);
	vector_add_vector(eye_pos, eye_pos, temp);
	vector_scale(temp, norm_dp, shiftz);
	vector_add_vector(cnt_pos, cnt_pos, temp);
	vector_add_vector(eye_pos, eye_pos, temp);

	//reset
	ftLookPos.ex = eye_pos[0]; ftLookPos.ey = eye_pos[1]; ftLookPos.ez = eye_pos[2];
	ftLookPos.cx = cnt_pos[0]; ftLookPos.cy = cnt_pos[1]; ftLookPos.cz = cnt_pos[2];
	ftLookPos.ux = norm_up[0]; ftLookPos.uy = norm_up[1]; ftLookPos.uz = norm_up[2];

	gluLookAt(ftLookPos.ex,ftLookPos.ey,ftLookPos.ez,
		ftLookPos.cx, ftLookPos.cy, ftLookPos.cz,
		ftLookPos.ux, ftLookPos.uy, ftLookPos.uz);
}

void mvcon_print_project_matrix(void)
{
	GLfloat matrix[16];
	glGetFloatv(GL_PROJECTION_MATRIX, matrix);
	//matrix is in column-major order
	ARF_Trace("projection matrix=");
	for(int i=0;i<4;i++)
	{
		ARF_Trace("\n\t");
		for(int j=0;j<4;j++)
			ARF_Trace("%f  ",matrix[j*4+i]);
	}
	ARF_Trace("\n");
}

void mvcon_print_modelview_matrix(void)
{
	GLfloat matrix[16];
	glGetFloatv(GL_MODELVIEW_MATRIX, matrix);
	//matrix is in column-major order
	ARF_Trace("model view matrix=");
	for(int i=0;i<4;i++)
	{
		ARF_Trace("\n\t");
		for(int j=0;j<4;j++)
			ARF_Trace("%f  ",matrix[j*4+i]);
	}
	ARF_Trace("\n");
}
void mvcon_context_menu(HINSTANCE hInstance, HWND hWnd, POINT pt, int hMvCam) 
{ 
    HMENU hmenu;            // top-level menu 
    HMENU hmenuTrackPopup;  // shortcut menu 
 
	static wchar_t path[MAX_PATH]={0};

    // Load the menu resource.  
    if ((hmenu = LoadMenu(hInstance, MAKEINTRESOURCE(IDR_MENU_RBUTTON))) == NULL) 
        return; 
 
    // TrackPopupMenu cannot display the menu bar so get 
    // a handle to the first shortcut menu.  
    hmenuTrackPopup = GetSubMenu(hmenu, 0); 
 
    // Display the shortcut menu. Track the right mouse 
    // button.  
    int code = TrackPopupMenu(hmenuTrackPopup, 
            TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, 
            pt.x, pt.y, 0, hWnd, NULL); 
	//PostMessage(hWnd, WM_COMMAND, code, 0);
	switch(code)
	{
	case ID_SAVE_PATH:
		mvcam_get_savepath(hMvCam, path);
		if(SelectPath(hWnd, path))
			mvcam_set_savepath(hMvCam, path);
		break;
	case ID_ADD_VIEWPOINT:
		mvcam_add_viewpoint(hMvCam, &ftLookPos);
		break;
	case ID_RESET_VIEWPOINT:
		mvcam_reset_viewpoint(hMvCam);
		break;
	case ID_DEFAULT_VIEWPOINT:
		mvcam_default_viewpoint_line(hMvCam);
		break;
	case ID_LOAD_3DSCENE:
		mvcam_get_savepath(hMvCam, path);
		if(SelectFile(hWnd, true, path, L"*.scn\0*.scn\0All Files\0*.*\0\0"))
			mvcon_load_scene(path);
		break;
	case ID_LOAD_MODEL:
		mvcam_get_savepath(hMvCam, path);
		if(SelectFile(hWnd, true, path, L"*.3dl\0*.3dl\0All Files\0*.*\0\0"))
		{
			mvcon_model_t model;
			mvcon_get_model(&model, path);
			mvcon_load_model(&model);
			ShowGLScene();
		}
		break;
	case ID_ADD_MODEL:
		mvcam_get_savepath(hMvCam, path);
		if(SelectFile(hWnd, true, path, L"*.3dl\0*.3dl\0All Files\0*.*\0\0"))
		{
			mvcon_model_t model;
			mvcon_get_model(&model, path);
			mvcon_add_model(&model);
			ShowGLScene();
		}
		break;
	case ID_UNLOAD_MODEL:
		mvcon_clear_model(1); //remain the bottom model and set visible
		mvLoadModel_list[0].visible = true;
		ShowGLScene();
		break;
	case ID_ABOUT:
		DialogBox(hInstance, (LPCTSTR)IDD_ABOUTBOX, hWnd, (DLGPROC)About);
		break;
	case ID_IMPORT_CAMPARAM://import camera intrinsic/extrinsic param from param.txt
		mvcam_get_savepath(hMvCam, path);
		if(SelectFile(hWnd, true, path, L"*.txt\0*.txt\0All Files\0*.*\0\0"))
		{
			int width, height;
			if(!mvcam_import_camparam(hMvCam, path))
			{
				MessageBoxW(hWnd, L"File not exists or not UCS2 format", L"Error", MB_OK);
				return;
			}
			mvcam_reset_size(hMvCam);
			mvcam_get_size(hMvCam, &width, &height);
			ResetGLWindow(width, height);
		}
		break;
	case ID_EXPORT_CAMPARAM://export camera intrinsic/extrinsic param to param.txt
		mvcam_get_savepath(hMvCam, path);
		if(SelectFile(hWnd, false, path, L"*.txt\0*.txt\0All Files\0*.*\0\0"))
		{
			mvcam_export_camparam(hMvCam, path);
		}
		break;
	} 
    // Destroy the menu.  
    DestroyMenu(hmenu); 
} 

// set initial browse path
static int CALLBACK BrowseCallbackProc(HWND   hWnd,   UINT   msg,   LPARAM   lp,   LPARAM   pData)   
{   
	if(msg == BFFM_INITIALIZED)   
	{
		SendMessage(hWnd,BFFM_SETSELECTIONW,TRUE,pData);   
	}
	return   0;   
} 
static int SelectPath(HWND hWnd, wchar_t *pBuffer)
{
    BROWSEINFOW   bf;  
    LPITEMIDLIST   lpitem;  
	wchar_t buf[MAX_PATH];
    memset(&bf,0,sizeof(bf));  
    bf.hwndOwner=hWnd;  
	bf.pszDisplayName = buf;
    bf.lpszTitle=L"Set Save Path";  
    bf.ulFlags=BIF_RETURNONLYFSDIRS | BIF_EDITBOX | BIF_USENEWUI;     //属性你可自己选择  
	bf.lpfn=BrowseCallbackProc;
	bf.lParam = (LPARAM)pBuffer;
	//HRESULT hr = SHParseDisplayName(pBuffer, NULL, (LPITEMIDLIST*)&bf.pidlRoot, NULL, NULL);
	lpitem=SHBrowseForFolderW(&bf);  
    if(!lpitem)     //如果没有选择路径则返回  
		return 0;
    //如果选择了路径则复制路径,返回路径长度  
	SHGetPathFromIDListW(lpitem, pBuffer);  
	return 1;
}

static int SelectFile(HWND hWnd, bool bOpen, wchar_t *pBuffer, wchar_t *ext)
{
	wchar_t buffer[MAX_PATH];
	OPENFILENAMEW ofn;
	memset(&ofn, 0, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = buffer;
	ofn.lpstrFile[0] = 0;
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrFilter = ext;
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = pBuffer;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	if(bOpen)
	{
		if(GetOpenFileNameW(&ofn) == TRUE)
		{
			arf_io_strcpy_w(pBuffer, buffer);
			return 1;
		}
	}
	else
	{
		if(GetSaveFileNameW(&ofn) == TRUE)
		{
			arf_io_strcpy_w(pBuffer, buffer);
			return 1;
		}
	}
	return 0;

}

void mvcon_switch_view_angle(int hMvCam)
{
	static int index = 0;
	int num = mvcam_get_viewpoint(hMvCam, 0, &ftLookPos);
	if(num>0)
	{
		if(index>=num)
			index = 0;
		num = mvcam_get_viewpoint(hMvCam, index, &ftLookPos);
		ARF_Assert(num>0, "mvcon_switch_view_angle, view num=%d\n", num);
		index++;
		mvcon_set_view_angle(LOOK_RELOAD);
	}
}

void mvcon_get_model(mvcon_model_t *model, wchar_t *path)
{
	model->hInst = LoadLibraryW(path);
	are_model_func_query_t query_inf = (are_model_func_query_t)GetProcAddress(model->hInst, "query_inf");
	model->draw		= (are_model_func_draw_t)query_inf(ARE_MODEL_INF_DRAW);
	model->ioctrl	= (are_model_func_ioctrl_t)query_inf(ARE_MODEL_INF_IOCTRL);
}

mvcon_model_t *mvcon_load_model(mvcon_model_t *model)
{
	if(model_num == 0)//add the bottom model
	{
	}
	else//never unload the bottom model, just set it unvisible
	{
		mvcon_clear_model(1);		
		mvLoadModel_list[0].visible = false;
	}
	return mvcon_add_model(model);
}

mvcon_model_t *mvcon_add_model(mvcon_model_t *model)
{
	if(model_num>=MAX_MODEL)
	{
		ARF_Assert(0, "mvcon_add_model: model_num=%d\n", model_num);
		return 0;
	}
	mvcam_get_glmatrix(&ftLookPos);
	float pos[3];
	mvcam_calc_model_pos(&ftLookPos, pos);
	model->location.centX = pos[0];
	model->location.centY = pos[1];
	model->location.centZ = pos[2];
	model->location.scaleX = 1.0f;
	model->location.scaleY = 1.0f;
	model->location.scaleZ = 1.0f;
	memset(model->angle, 0, sizeof(model->angle));
	//rotate speed along x,y,z-axis
	model->speed_rot[0] = 0.8f;
	model->speed_rot[1] = 0.5f;
	model->speed_rot[2] = 0.3f;
	model->visible = true;
	mvcon_model_t *new_model = &mvLoadModel_list[model_num];
	memcpy(new_model, model, sizeof(mvcon_model_t));
	model_num++;
	//load resource here
	return new_model;
}
void mvcon_clear_model(int from)
{
	ARF_Assert(from>=0, "mvcon_clear_model:first=%d\n", from);
	for(int i=from; i<model_num; i++)
	{
		mvcon_model_t *model = &mvLoadModel_list[i];
		//unload dll file, if any loaded
		if(model->hInst)
			FreeLibrary(model->hInst);
	}
	model_num = from;
}
void mvcon_reload_model(void)
{
	for(int i=0; i<model_num; i++)
	{
		mvcon_model_t *model = &mvLoadModel_list[i];
		if(model->ioctrl)
			model->ioctrl(ARE_MODEL_OPT_LOAD_TEXTURE, 0, 0);
	}
}

void mvcon_draw_model(void)
{
	for(int i=0; i<model_num; i++)
	{
		mvcon_model_t *model = &mvLoadModel_list[i];
		//unload dll file first, if any loaded
		if(model->visible)
		{
			if(model->draw)
				model->draw(&model->location, model->angle);
		}
	}
}
void mvcon_model_animate(void)
{
	for(int i=0; i<model_num; i++)
	{
		mvcon_model_t *model = &mvLoadModel_list[i];
		model->angle[0]+=model->speed_rot[0];
		model->angle[1]+=model->speed_rot[1];
		model->angle[2]+=model->speed_rot[2];
	}
}

void mvcon_load_3dl(wchar_t *path, float back, float left, float bottom, float longz, float width, float height)
{
	mvcon_model_t model;
	mvcon_get_model(&model, path);
	mvcon_model_t *mdl = mvcon_load_model(&model);
	if(mdl && mdl->ioctrl)
	{
		are_model_cubic_t cubic;
		cubic.left  = left;  cubic.bottom = bottom; cubic.back = back;
		cubic.width = width; cubic.height = height; cubic.longz = longz;
		//get position from location
		mdl->ioctrl(ARE_MODEL_OPT_CENTERSCALE, &cubic, &mdl->location);
	}
	ShowGLScene();
}
void mvcon_load_scene(wchar_t *path)
{
	mvcon_scene_t scene;
	if(!mvcam_scn_read(path, &scene))
		return;

	mvcon_clear_model(1);
	mvLoadModel_list[0].visible = false;
	for(int i=0; i<scene.num; i++)
	{
		mvcon_model_t model;
		mvcon_get_model(&model, scene.model[i]);
		mvcon_model_t *mdl = mvcon_add_model(&model);
		if(mdl && mdl->ioctrl)
		{
			//get position from location
			mdl->ioctrl(ARE_MODEL_OPT_CENTERSCALE, &scene.cubic[i], &mdl->location);
		}
		mdl->angle[0] = scene.angle[i][0];//x-axis
		mdl->angle[1] = scene.angle[i][1];//y-axis
		mdl->angle[2] = scene.angle[i][2];//z-axis
		mdl->speed_rot[0] = scene.speed_rot[i][0];//x-axis
		mdl->speed_rot[1] = scene.speed_rot[i][1];//y-axis
		mdl->speed_rot[2] = scene.speed_rot[i][2];//z-axis
	}	
	ShowGLScene();
}

// Message handler for about box.
LRESULT CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG:
		return TRUE;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) 
		{
			EndDialog(hDlg, LOWORD(wParam));
			return TRUE;
		}
		if (LOWORD(wParam) == ID_DIALOG_INFO)
		{
			EndDialog(hDlg, LOWORD(wParam));
			ShellExecuteA( NULL,
				"open",
				"http://www.escience.cn/people/zhanglijun/index.html",
				NULL,   NULL,   SW_SHOWNORMAL   );
			return TRUE;
		}
		break;
	}
	return FALSE;
}
