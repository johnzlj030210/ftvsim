/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
Description: OpenGL project matrix <=> Camera intrinsic-extrinsic param matrix
******************************/
#include <windows.h>		// Header File For Windows
#include <gl\gl.h>			// Header File For The OpenGL32 Library
#include <gl\glu.h>			// Header File For The GLu32 Library
#include <math.h>

#include <cv\cxcore.h>
#include <cv\cv.h>
//#include <cv\highgui.h>
#include <cv\cvaux.h>

#include "are_inc.h"
#include "mvcam_snapshot.h"
#include "mvcam_vec.h"

static void calc_proj_matrix(float *intrinsic_matrix, float *matrix, int width, int height);
static void calc_view_matrix(float *extrinsic_matrix, float *matrix);
static void calc_intrinsic_param(float *matrix, float *intrinsic_matrix, int width, int height);
static void calc_extrinsic_param(float *matrix, float *extrinsic_matrix);
static void calc_rotate_translate_vector(float *extrinsic_matrix, float *rotate, float *shift);

extern "C" void mvcon_print_project_matrix(void);
extern "C" void mvcon_print_modelview_matrix(void);

bool mvcam_import_camparam(int handle, wchar_t *filename)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	if(!mvcam_param_read(filename, pObj))
		return false;
	//extrinsic parameter
	for(int i=0; i<pObj->num; i++)
	{
		mvcam_sub_t *sub = &pObj->sub_cam[i];
		calc_proj_matrix(sub->intrinsic_matrix, sub->proj_matrix, pObj->width, pObj->height);
		calc_view_matrix(sub->extrinsic_matrix, sub->view_matrix);
		sub->isMatUsed = true;
		mvcam_getLookpos_fromview(sub);
	}
	pObj->dirty = 1;
	return true;
}

void mvcam_export_camparam(int handle, wchar_t *filename)
{
	mvcam_t *pObj = (mvcam_t *)handle;
	//save
	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	glPushMatrix();										// Store The Projection Matrix

	GLfloat matrix[16];
	//extrinsic parameter
	for(int i=0; i<pObj->num; i++)
	{
		mvcam_sub_t *sub = &pObj->sub_cam[i];
		glLoadIdentity();									// Reset The Projection Matrix
		if(!sub->isMatUsed)
		{
			gluPerspective(sub->fovy, sub->aspect, sub->znear, sub->zfar);
		}
		else
		{
			glLoadMatrixf(sub->proj_matrix);
		}
		glGetFloatv(GL_PROJECTION_MATRIX, matrix);
		calc_intrinsic_param(matrix, sub->intrinsic_matrix, pObj->width, pObj->height);

		glLoadIdentity();									// Reset The Projection Matrix
		if(!sub->isMatUsed)
		{
			gluLookAt(sub->ex, sub->ey, sub->ez,
					sub->cx, sub->cy, sub->cz,
					sub->ux, sub->uy, sub->uz);
		}
		else
		{
			glLoadMatrixf(sub->view_matrix);
		}
		glGetFloatv(GL_PROJECTION_MATRIX, matrix);
		calc_extrinsic_param(matrix, sub->extrinsic_matrix);
		calc_rotate_translate_vector(sub->extrinsic_matrix, sub->rotate, sub->shift);
	}
	mvcam_param_write(filename, pObj);
	//restore
	glPopMatrix();										// Restore The Old Projection Matrix
}

void mvcam_getLookpos_fromview(mvcam_sub_t *ftLookPos)
{
	//ex,ey,ez will be used in getting depth image
	ftLookPos->ex = ftLookPos->view_matrix[3*4+0];
	ftLookPos->ey = ftLookPos->view_matrix[3*4+1];
	ftLookPos->ez = ftLookPos->view_matrix[3*4+2];
	//pespect
	float M[16];
	M[0*4+0] = ftLookPos->proj_matrix[0*4+0];
	M[0*4+1] = ftLookPos->proj_matrix[1*4+0];
	M[0*4+2] = ftLookPos->proj_matrix[2*4+0];
	M[0*4+3] = ftLookPos->proj_matrix[3*4+0];
	M[1*4+0] = ftLookPos->proj_matrix[0*4+1];
	M[1*4+1] = ftLookPos->proj_matrix[1*4+1];
	M[1*4+2] = ftLookPos->proj_matrix[2*4+1];
	M[1*4+3] = ftLookPos->proj_matrix[3*4+1];
	M[2*4+0] = ftLookPos->proj_matrix[0*4+2];
	M[2*4+1] = ftLookPos->proj_matrix[1*4+2];
	M[2*4+2] = ftLookPos->proj_matrix[2*4+2];
	M[2*4+3] = ftLookPos->proj_matrix[3*4+2];
	M[3*4+0] = ftLookPos->proj_matrix[0*4+3];
	M[3*4+1] = ftLookPos->proj_matrix[1*4+3];
	M[3*4+2] = ftLookPos->proj_matrix[2*4+3];
	M[3*4+3] = ftLookPos->proj_matrix[3*4+3];
	float tan_a = 1/M[0*4+0];
	float tan_b = 1/M[1*4+1];
	float fovx = DEGREE(atan(tan_a)*2);
	float fovy = DEGREE(atan(tan_b)*2);
	ftLookPos->fovy = fovy;
	ftLookPos->aspect = tan_a/tan_b;
	ftLookPos->zfar = M[2*4+3]/(M[2*4+2]+1);
	ftLookPos->znear = M[2*4+3]/(M[2*4+2]-1);
	//look at
	float A[9],a[3],b[3];
	//B=[view_matrix]', A=B(:,1:3), a=B(:,4)
	//[ex,ey,ez] = -inv(A)*a
	A[0*3+0] = ftLookPos->view_matrix[0*4+0];
	A[1*3+0] = ftLookPos->view_matrix[0*4+1];
	A[2*3+0] = ftLookPos->view_matrix[0*4+2];
	A[0*3+1] = ftLookPos->view_matrix[1*4+0];
	A[1*3+1] = ftLookPos->view_matrix[1*4+1];
	A[2*3+1] = ftLookPos->view_matrix[1*4+2];
	A[0*3+2] = ftLookPos->view_matrix[2*4+0];
	A[1*3+2] = ftLookPos->view_matrix[2*4+1];
	A[2*3+2] = ftLookPos->view_matrix[2*4+2];
	a[0] = ftLookPos->view_matrix[3*4+0];
	a[1] = ftLookPos->view_matrix[3*4+1];
	a[2] = ftLookPos->view_matrix[3*4+2];

	int err = mat_brinv(A, 3);
	mat_brmul(A, a, 3, 3, 1, b);
	ftLookPos->ex = -b[0];
	ftLookPos->ey = -b[1];
	ftLookPos->ez = -b[2];
}

void mvcam_get_glmatrix(mvcam_sub_t *sub)
{
	if(!sub->isMatUsed)
	{
		glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
		glPushMatrix();										// Store The Projection Matrix

		glLoadIdentity();									// Reset The Projection Matrix
		gluPerspective(sub->fovy, sub->aspect, sub->znear, sub->zfar);
		glGetFloatv(GL_PROJECTION_MATRIX, sub->proj_matrix);

		glPopMatrix();										// Restore The Old Projection Matrix
	}
	float mat1[16],mat2[16], mat3[16];

	GLfloat all_mat[16];
	glGetFloatv(GL_PROJECTION_MATRIX, all_mat);
	//proj_matrix * view_matrix = all_mat

	mat_tranv(sub->proj_matrix, mat1, 4);
	int err = mat_brinv(mat1, 4);
	ARF_Assert(err, "mvcam_add_viewpoint: mat_brinv fail\n");
	mat_tranv(all_mat, mat2, 4);
	mat_brmul(mat1, mat2, 4, 4, 4, mat3);
	mat_tranv(mat3, sub->view_matrix, 4);
}

void mvcam_calc_model_pos(mvcam_sub_t *sub, float *pos)
{
	float A[9],a[3];
	//B=[view_matrix]', A=B(:,1:3), a=B(:,4)
	//[ex,ey,ez] = -inv(A)*a
	A[0*3+0] = sub->view_matrix[0*4+0];
	A[1*3+0] = sub->view_matrix[0*4+1];
	A[2*3+0] = sub->view_matrix[0*4+2];
	A[0*3+1] = sub->view_matrix[1*4+0];
	A[1*3+1] = sub->view_matrix[1*4+1];
	A[2*3+1] = sub->view_matrix[1*4+2];
	A[0*3+2] = sub->view_matrix[2*4+0];
	A[1*3+2] = sub->view_matrix[2*4+1];
	A[2*3+2] = sub->view_matrix[2*4+2];
	a[0] = -sub->view_matrix[3*4+0];
	a[1] = -sub->view_matrix[3*4+1];
	a[2] = -sub->view_matrix[3*4+2]-OBJECT_DISTANCE;

	int err = mat_brinv(A, 3);
	mat_brmul(A, a, 3, 3, 1, pos);
}

static void calc_proj_matrix(float *intrinsic_matrix, float *matrix, int width, int height)
{
	float W = (float)width, H = (float)height;
	float znear = Z_NEAR_VAL, zfar = Z_FAR_VAL;
	float ax = intrinsic_matrix[0*3+0];
	float ay = intrinsic_matrix[1*3+1];
	float x0 = intrinsic_matrix[2*3+0];
	float y0 = intrinsic_matrix[2*3+1];

	memset(matrix, 0, 16*sizeof(float));
	matrix[0*4+0] = 2*ax/W;
	matrix[1*4+1] = 2*ay/H;
	matrix[2*4+0] = 1-2*x0/W;
	matrix[2*4+1] = 1-2*y0/H;
	matrix[2*4+2] = -(zfar+znear)/(zfar-znear);
	matrix[3*4+2] = -(2*znear*zfar)/(zfar-znear);
	matrix[2*4+3] = -1;
}
static void calc_view_matrix(float *extrinsic_matrix, float *matrix)
{
	for(int i=0; i<4; i++)
	{
		for(int j=0; j<3; j++)
		{
			matrix[i*4+j] = extrinsic_matrix[i*3+j];
		}
	}
	matrix[0*4+3] = 0;
	matrix[1*4+3] = 0;
	matrix[2*4+3] = 0;
	matrix[3*4+3] = 1;
}

static void calc_intrinsic_param(float *matrix, float *intrinsic_matrix, int width, int height)
{
	float W = (float)width, H = (float)height;
	float a = matrix[0*4+0];
	float b = matrix[1*4+1];
	float m = matrix[2*4+0];
	float n = matrix[2*4+1];
	memset(intrinsic_matrix, 0, 9*sizeof(float));
	intrinsic_matrix[0*3+0] = a*W/2;
	intrinsic_matrix[1*3+1] = b*H/2;
	intrinsic_matrix[2*3+0] = (1-m)*W/2;
	intrinsic_matrix[2*3+1] = (1-n)*H/2;
	intrinsic_matrix[2*3+2] = 1;
}
static void calc_extrinsic_param(float *matrix, float *extrinsic_matrix)
{
	for(int i=0; i<4; i++)
	{
		for(int j=0; j<3; j++)
		{
			extrinsic_matrix[i*3+j] = matrix[i*4+j];
		}
	}
}
static void calc_rotate_translate_vector(float *extrinsic_matrix, float *rotate, float *shift)
{
	CvMat mat1 = cvMat(3,3, CV_32FC1, extrinsic_matrix);//read 3x3
	CvMat *rotation_matrix = cvCreateMat(3,3,CV_32FC1);
	CvMat *rotation_vector = cvCreateMat(3,1,CV_32FC1);

	cvTranspose(&mat1, rotation_matrix); //matrix transpose

	cvRodrigues2( rotation_matrix, rotation_vector );//rodrigues transform

	float *dots = rotation_vector->data.fl;
	rotate[0]=dots[0];
	rotate[1]=dots[1];
	rotate[2]=dots[2];

	shift[0] = extrinsic_matrix[3*3+0];
	shift[1] = extrinsic_matrix[3*3+1];
	shift[2] = extrinsic_matrix[3*3+2];
}
