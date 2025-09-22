/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#ifndef _MVCAM_SNAPSHOT_H_
#define _MVCAM_SNAPSHOT_H_

#define MVCAM_MAX_NUM 50 //maximum view position
#define FOVY_DEGREE 60.0f
#define Z_NEAR_VAL 0.1f
#define Z_FAR_VAL  200.0f
#define OBJECT_DISTANCE 10.0f
#define MVCON_SCENE_SIZE 50 //maximum model number in a scene

typedef void(*mvcam_snapshot_cb)(void);

typedef struct
{//WARNING: must be float, not double, for scanf/sprintf
	//perspective
	float fovy, aspect;
	float znear,zfar;
	//lookat
	float ex,ey,ez;//......eye
	float cx,cy,cz;//......center
	float ux,uy,uz;//......up
	//projection matrix
	float proj_matrix[16];//projection matrix, Specifies a pointer a to 4*4 matrix stored in column-major order as sixteen consecutive values
	float view_matrix[16];//model view matrix, Specifies a pointer a to 4*4 matrix stored in column-major order as sixteen consecutive values
	//intrinsic/extrinsic param matrix
	float intrinsic_matrix[9];
	float extrinsic_matrix[12];
	//rotate translate vector
	float rotate[3];
	float shift[3];
	//others
	bool isMatUsed;//if true, use proj_matrix/view_matrix instead of other params
	float MinZ, MaxZ;
}mvcam_sub_t;
typedef struct
{
	int num;
	int width, height;
	int index;
	mvcam_sub_t sub_cam[MVCAM_MAX_NUM];
	mvcam_snapshot_cb Render_1frame;//callback
	wchar_t savepath[100];
	wchar_t config[100];//configure file pathname
	int dirty;
}mvcam_t;

typedef struct
{
	int num;//model number
	wchar_t model[MVCON_SCENE_SIZE][50];	//file list
	are_model_cubic_t cubic[MVCON_SCENE_SIZE];	//position list
	float angle[MVCON_SCENE_SIZE][3]; //rotate with x,y,z-axis
	float speed_rot[MVCON_SCENE_SIZE][3]; //rotate with x,y,z-axis
}mvcon_scene_t;

#ifdef __cplusplus
extern "C" {
#endif

int mvcam_open(int width, int height, void* draw);
void mvcam_close(int handle);
void mvcam_reset_size(int handle);
void mvcam_get_size(int handle, int *width, int *height);
void mvcam_snapshot(int handle);
void mvcam_set_savepath(int handle, wchar_t *path);
void mvcam_get_savepath(int handle, wchar_t *path);
void mvcam_add_viewpoint(int handle, mvcam_sub_t *ftLookPos);
// return the view angle number
int mvcam_get_viewpoint(int handle, int index, mvcam_sub_t *ftLookPos);
void mvcam_reset_viewpoint(int handle);
void mvcam_default_viewpoint_line(int handle);
void mvcam_default_viewpoint_line2(int handle);//epi-polar parallel

void mvcam_config_read(wchar_t *filename, mvcam_t *info);
void mvcam_config_write(wchar_t *filename, mvcam_t *info);
bool mvcam_param_read(wchar_t *filename, mvcam_t *info);
void mvcam_param_write(wchar_t *filename, mvcam_t *info);
void mvcam_get_config_size(int *width, int *height);
bool mvcam_scn_read(wchar_t *filename, mvcon_scene_t *scene);
// import/export camera parameter
bool mvcam_import_camparam(int handle, wchar_t *filename);
void mvcam_export_camparam(int handle, wchar_t *filename);
void mvcam_getLookpos_fromview(mvcam_sub_t *ftLookPos);
void mvcam_get_glmatrix(mvcam_sub_t *ftLookPos);
void mvcam_calc_model_pos(mvcam_sub_t *sub, float *pos);

#ifdef __cplusplus
}
#endif

#endif //_MVCAM_SNAPSHOT_H_