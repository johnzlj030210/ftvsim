/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#include "math.h"
#include "are_inc.h"
#include "mvcam_vec.h"

void vector_normalize(double *vec1, double *vec0)
{
	double mod=vector_mod1(vec0);
	vec1[0]=vec0[0]/mod;
	vec1[1]=vec0[1]/mod;
	vec1[2]=vec0[2]/mod;
}
void vector_normal_line(double *vec2, double *vec0, double *vec1)
{
	double a,b,c,e,f,g;
	a=vec0[0]; b=vec0[1]; c=vec0[2];
	e=vec1[0]; f=vec1[1]; g=vec1[2];
	vec2[0] = b*g-c*f;
	vec2[1] = -(a*g-c*e);
	vec2[2] = a*f-b*e;
	vector_normalize(vec2, vec2);
}
double vector_inner_product(double *vec0, double *vec1)
{
	return vec0[0]*vec1[0] + vec0[1]*vec1[1] + vec0[2]*vec1[2];
}

void vector_scale(double *vec1, double *vec0, double factor)
{
	vec1[0] = vec0[0]*factor;
	vec1[1] = vec0[1]*factor;
	vec1[2] = vec0[2]*factor;
}
