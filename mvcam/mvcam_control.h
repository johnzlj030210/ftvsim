/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
enum //camera position
{
	LOOK_UNCHANGED = 100,
	LOOK_RESET,
	LOOK_RELOAD,
	LOOK_ROTATE_X,
	LOOK_ROTATE_Y,
	LOOK_ROTATE_Z,
	LOOK_MOVE_X,
	LOOK_MOVE_Y,
	LOOK_MOVE_Z,
};

typedef struct
{
	HMODULE hInst;//loaded dll file
	are_model_func_draw_t draw; //pointer to ghe GLDraw function
	are_model_func_ioctrl_t ioctrl;//ioctrl
	are_model_centscale_t location;//center,scale
	float angle[3];//angle with x,y,z-axis
	float speed_rot[3];//rotate speed along x,y,z-axis
	bool visible;	//can be seen or not
}mvcon_model_t;

#ifdef __cplusplus
extern "C" {
#endif

void mvcon_context_menu(HINSTANCE hInstance, HWND hwnd, POINT pt, int hMvCam);
void mvcon_set_perspective(float fovy, float aspect, float znear, float zfar);
void mvcon_reset_perspective(void);
void mvcon_set_view_angle(int dir);
void mvcon_change_view(int dir, float delta);
void mvcon_switch_view_angle(int hMvCam);
void mvcon_print_project_matrix(void);
void mvcon_print_modelview_matrix(void);
void mvcon_get_model(mvcon_model_t *model, wchar_t *path);
mvcon_model_t *mvcon_load_model(mvcon_model_t *model);
mvcon_model_t *mvcon_add_model(mvcon_model_t *model);
void mvcon_clear_model(int from);//clear models from from to the end
void mvcon_reload_model(void);//reload resource after window changed or snapshot
void mvcon_draw_model(void);
void mvcon_model_animate(void);
void mvcon_load_3dl(wchar_t *path, float back, float left, float bottom, float longz, float width, float height);
void mvcon_load_scene(wchar_t *path);

GLvoid mvcon_build_font(HDC hDC);								// Build Our Bitmap Font
GLvoid mvcon_kill_font(GLvoid);								// Delete The Font List
void mvcon_show_info(int opt);

#ifdef __cplusplus
}
#endif
