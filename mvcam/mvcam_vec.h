/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#ifndef _MVCAM_VEC_H_
#define _MVCAM_VEC_H_

#define PI		3.141592653589793
#define ARC(x)	((x)*2*PI/360) //degree to arc
#define DEGREE(x) ((x)*360/(2*PI))

#define vector_set_xyz(VECTOR1,x,y,z)	(VECTOR1)[0]=x;(VECTOR1)[1]=y;(VECTOR1)[2]=z;
#define vector_set_vector(VECTOR1, VECTOR0)	\
			(VECTOR1)[0]=(VECTOR0)[0];		\
			(VECTOR1)[1]=(VECTOR0)[1];		\
			(VECTOR1)[2]=(VECTOR0)[2];
			
#define vector_add_vector(VECTOR2, VECTOR0, VECTOR1)	\
			(VECTOR2)[0]=(VECTOR0)[0]+(VECTOR1)[0];		\
			(VECTOR2)[1]=(VECTOR0)[1]+(VECTOR1)[1];		\
			(VECTOR2)[2]=(VECTOR0)[2]+(VECTOR1)[2];
#define vector_add_xyz(VECTOR2, VECTOR0, x, y, z)		\
			(VECTOR2)[0]=(VECTOR0)[0]+(x);				\
			(VECTOR2)[1]=(VECTOR0)[1]+(y);				\
			(VECTOR2)[2]=(VECTOR0)[2]+(z);
#define vector_minus_vector(VECTOR2, VECTOR0, VECTOR1)	\
			(VECTOR2)[0]=(VECTOR0)[0]-(VECTOR1)[0];		\
			(VECTOR2)[1]=(VECTOR0)[1]-(VECTOR1)[1];		\
			(VECTOR2)[2]=(VECTOR0)[2]-(VECTOR1)[2];
#define vector_minus_xyz(VECTOR2, VECTOR0, x, y, z)	\
			(VECTOR2)[0]=(VECTOR0)[0]-(x);		\
			(VECTOR2)[1]=(VECTOR0)[1]-(y);		\
			(VECTOR2)[2]=(VECTOR0)[2]-(z);
#define vector_mod1(VECTOR)	pow((VECTOR)[0]*(VECTOR)[0]			\
									+(VECTOR)[1]*(VECTOR)[1]	\
									+(VECTOR)[2]*(VECTOR)[2], 0.5)
#ifdef __cplusplus
extern "C" {
#endif

void vector_normalize(double *vec1, double *vec0);
void vector_normal_line(double *vec2, double *vec0, double *vec1);
double vector_inner_product(double *vec0, double *vec1);
void vector_scale(double *vec1, double *vec0, double factor);
int mat_brinv(float a[], int n);
void mat_brmul(float a[], float b[],int m,int n,int k,float c[]);
void mat_tranv(float a[], float b[], int n);

#ifdef __cplusplus
}
#endif

#endif //_MVCAM_VEC_H_