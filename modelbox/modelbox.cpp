/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
// model1.cpp : Defines the exported functions for the DLL application.
//

#include "stdafx.h"
#include <stdlib.h>			// Header File For Standard Input/Output
#include <windows.h>		// Header File For Windows
#include <gl\gl.h>			// Header File For The OpenGL32 Library
#include <gl\glu.h>			// Header File For The GLu32 Library
#include <gl\glaux.h>		// Header File For The Glaux Library
#include "math.h"
#include "are_inc.h"
#include "resource.h"

extern HINSTANCE hInstance;

GLfloat	xrot;				// X Rotation
GLfloat	yrot;				// Y Rotation
GLfloat xspeed = 0.1f;				// X Rotation Speed
GLfloat yspeed = 0.2f;				// Y Rotation Speed

GLfloat LightAmbient[]=		{ 0.5f, 0.5f, 0.5f, 1.0f };
GLfloat LightDiffuse[]=		{ 1.0f, 1.0f, 1.0f, 1.0f };
GLfloat LightPosition[]=	{ 0.0f, 0.0f, 2.0f, 1.0f };

GLuint	filter = 2;				// Which Filter To Use
GLuint	texture[6];			// Storage For 6 Textures

static AUX_RGBImageRec *TextureImage[6] = {};					// Create Storage Space For The Texture
int UnLoad(void);
int InitGL(void);										// All Setup For OpenGL Goes Here
int DeinitGL(void);

AUX_RGBImageRec *LoadBMP(WORD SOURCE_ID)				// Loads A Bitmap Image
{
	HBITMAP hBit = LoadBitmap(hInstance, MAKEINTRESOURCE(SOURCE_ID));
	BITMAP bitmap;
	GetObject(hBit, sizeof(BITMAP), &bitmap );
	AUX_RGBImageRec *rec = new AUX_RGBImageRec;
	rec->sizeX = bitmap.bmWidth;
	rec->sizeY = bitmap.bmHeight;
	int data_size = bitmap.bmWidthBytes*bitmap.bmHeight;
	rec->data = (unsigned char*)new char[data_size];
		glPixelStorei(GL_PACK_SWAP_BYTES, 1);
	GetBitmapBits(hBit, data_size, rec->data);
	
	unsigned char *line = rec->data;
	for(int j=0; j<rec->sizeY; j++)
	{
		for(int i=0; i<bitmap.bmWidthBytes; i+=4)
		{
			unsigned char temp = line[i];
			line[i] = line[i+2];
			line[i+2]=temp;
		}
		line += bitmap.bmWidthBytes;
	}
	return rec;										// If Load Failed Return NULL
}

int LoadGLTextures(void)									// Load Bitmaps And Convert To Textures
{
	int i;
	for(i=0; i<6; i++)
	{
		if (!TextureImage[i])
			return FALSE;
	}

	// Create MipMapped Texture
	for(i=0; i<6; i++)
	{
		glBindTexture(GL_TEXTURE_2D, texture[i]);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_NEAREST);
		gluBuild2DMipmaps(GL_TEXTURE_2D, 4,
			TextureImage[i]->sizeX,
			TextureImage[i]->sizeY,
			GL_RGBA, GL_UNSIGNED_BYTE,
			TextureImage[i]->data);
	}
	return TRUE;										// Return The Status
}
//load resource
int PreLoad(void)
{
	// Load The Bitmap, Check For Errors, If Bitmap's Not Found Quit
	if(!TextureImage[0])
		TextureImage[0] = LoadBMP(IDB_BITMAP1);
	if(!TextureImage[0])
		return FALSE;
	if(!TextureImage[1])
		TextureImage[1] = LoadBMP(IDB_BITMAP2);
	if(!TextureImage[1])
		return FALSE;
	if(!TextureImage[2])
		TextureImage[2] = LoadBMP(IDB_BITMAP3);
	if(!TextureImage[2])
		return FALSE;
	if(!TextureImage[3])
		TextureImage[3] = LoadBMP(IDB_BITMAP4);
	if(!TextureImage[3])
		return FALSE;
	if(!TextureImage[4])
		TextureImage[4] = LoadBMP(IDB_BITMAP5);
	if(!TextureImage[4])
		return FALSE;
	if(!TextureImage[5])
		TextureImage[5] = LoadBMP(IDB_BITMAP6);
	if(!TextureImage[5])
		return FALSE;

	glGenTextures(6, &texture[0]);					// Create Textures

	if (!LoadGLTextures())								// Jump To Texture Loading Routine
	{
		UnLoad();
		return FALSE;									// If Texture Didn't Load Return FALSE
	}
	return TRUE;										// Initialization Went OK
}
int InitGL(void)										// All Setup For OpenGL Goes Here
{
	glEnable(GL_TEXTURE_2D);							// Enable Texture Mapping
	glShadeModel(GL_SMOOTH);							// Enable Smooth Shading
	glClearColor(0.0f, 0.0f, 0.0f, 0.5f);				// Black Background
	glClearDepth(1.0f);									// Depth Buffer Setup
	glEnable(GL_DEPTH_TEST);							// Enables Depth Testing
	glDepthFunc(GL_LEQUAL);								// The Type Of Depth Testing To Do
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);	// Really Nice Perspective Calculations

	glLightfv(GL_LIGHT1, GL_AMBIENT, LightAmbient);		// Setup The Ambient Light
	glLightfv(GL_LIGHT1, GL_DIFFUSE, LightDiffuse);		// Setup The Diffuse Light
	glLightfv(GL_LIGHT1, GL_POSITION,LightPosition);	// Position The Light
	glEnable(GL_LIGHT1);								// Enable Light One
	return TRUE;
}

//set GL env, draw, revise GL env
int DrawGLScene(are_model_centscale_t *pos, float* rot)
{
	InitGL();
	glMatrixMode(GL_MODELVIEW);							// Select The Modelview Matrix
	glLoadIdentity();									// Reset The Modelview Matrix

	glTranslatef(pos->centX, pos->centY, pos->centZ);
	glScalef(pos->scaleX, pos->scaleY, pos->scaleZ);
	glRotatef(rot[0],1.0f,0.0f,0.0f);
	glRotatef(rot[1],0.0f,1.0f,0.0f);
	glRotatef(rot[2],0.0f,0.0f,1.0f);

	glBindTexture(GL_TEXTURE_2D, texture[0]);
	glBegin(GL_QUADS);
		// revise normal color
		glColor3f(1.0f,1.0f,1.0f);	
		// Back Face
		glNormal3f( 0.0f, 0.0f,-1.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
		glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f,  1.0f, -1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex3f( 1.0f,  1.0f, -1.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex3f( 1.0f, -1.0f, -1.0f);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, texture[1]);
	glBegin(GL_QUADS);
		// revise normal color
		glColor3f(1.0f,1.0f,1.0f);	
		// Right face
		glNormal3f( 1.0f, 0.0f, 0.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex3f( 1.0f, -1.0f, -1.0f);
		glTexCoord2f(0.0f, 0.0f); glVertex3f( 1.0f,  1.0f, -1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex3f( 1.0f,  1.0f,  1.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex3f( 1.0f, -1.0f,  1.0f);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, texture[2]);
	glBegin(GL_QUADS);
		// revise normal color
		glColor3f(1.0f,1.0f,1.0f);	
		// Front Face
		glNormal3f( 0.0f, 0.0f, 1.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex3f(-1.0f, -1.0f,  1.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex3f( 1.0f, -1.0f,  1.0f);
		glTexCoord2f(0.0f, 0.0f); glVertex3f( 1.0f,  1.0f,  1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex3f(-1.0f,  1.0f,  1.0f);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, texture[3]);
	glBegin(GL_QUADS);
		// revise normal color
		glColor3f(1.0f,1.0f,1.0f);	
		// Left Face
		glNormal3f(-1.0f, 0.0f, 0.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f, -1.0f,  1.0f);
		glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f,  1.0f,  1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex3f(-1.0f,  1.0f, -1.0f);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, texture[4]);
	glBegin(GL_QUADS);
		// revise normal color
		glColor3f(1.0f,1.0f,1.0f);	
		// Top Face
		glNormal3f( 0.0f, 1.0f, 0.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f,  1.0f, -1.0f);
		glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f,  1.0f,  1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex3f( 1.0f,  1.0f,  1.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex3f( 1.0f,  1.0f, -1.0f);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, texture[5]);
	glBegin(GL_QUADS);
		// revise normal color
		glColor3f(1.0f,1.0f,1.0f);	
		// Bottom Face
		glNormal3f( 0.0f,-1.0f, 0.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
		glTexCoord2f(0.0f, 0.0f); glVertex3f( 1.0f, -1.0f, -1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex3f( 1.0f, -1.0f,  1.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex3f(-1.0f, -1.0f,  1.0f);
	glEnd();

	DeinitGL();
	return TRUE;										// Keep Going
}
//unload resource
int DeinitGL(void)
{
	glDisable(GL_TEXTURE_2D);							// Disable Texture Mapping
	return TRUE;										// Keep Going
}
int UnLoad(void)
{
	for(int i=0; i<6; i++)
	{
		if (TextureImage[i])								// If Texture Exists
		{
			if (TextureImage[i]->data)						// If Texture Image Exists
				free(TextureImage[i]->data);				// Free The Texture Image Memory
			free(TextureImage[i]);							// Free The Image Structure
			TextureImage[i] = 0;
		}
	}
	return TRUE;
}

int Ioctrl(int opt, void *param1, void *param2)
{
	switch(opt)
	{
		break;
	case ARE_MODEL_OPT_LOAD_TEXTURE:
		if (!LoadGLTextures())								// Jump To Texture Loading Routine
			return FALSE;									// If Texture Didn't Load Return FALSE
		break;
	case ARE_MODEL_OPT_CENTERSCALE:
		are_model_cubic_t *cubic = (are_model_cubic_t*)param1;
		are_model_centscale_t *locate = (are_model_centscale_t*)param2;
		locate->centX	= cubic->left		+ cubic->width/2;
		locate->centY	= cubic->bottom		+ cubic->height/2;
		locate->centZ	= cubic->back 		+ cubic->longz/2;
		locate->scaleX	= cubic->width/2;
		locate->scaleY	= cubic->height/2;
		locate->scaleZ	= cubic->longz/2;
		break;
	}
	return TRUE;
}

extern "C" __declspec( dllexport ) void *query_inf(int index)
{
	switch(index)
	{
	case ARE_MODEL_INF_DRAW:
		return (void*)DrawGLScene;//set GL env, draw, revise GL env
	case ARE_MODEL_INF_IOCTRL:
		return (void*)Ioctrl;
	}
	return 0;
}
