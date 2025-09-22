/*******************************
Author: Zhang Li-jun
Company: Chinese Accademic Science
Time: 2014-9-20
******************************/
#include <windows.h>		// Header File For Windows
#include <gl\gl.h>			// Header File For The OpenGL32 Library
#include <gl\glu.h>			// Header File For The GLu32 Library

#include "are_inc.h"
#include "mvcam_control.h"

static GLuint	base;				// Base Display List For The Font Set
#define TEXT_AREA_W 640
#define TEXT_AREA_H 480
#define FONT_HEIGHT 16

#define SHOW_CHINESE_CHAR
//UNICODE Chinese char: 0x4E00¡«0x9FA5
#define CHINESE_CHAR_START 0x5300
#define CHINESE_CHAR_END   0x9600

GLvoid mvcon_build_font(HDC hDC)								// Build Our Bitmap Font
{
	HFONT	font;										// Windows Font ID
	HFONT	oldfont;									// Used For Good House Keeping

#ifdef SHOW_CHINESE_CHAR
	base = glGenLists(96+CHINESE_CHAR_END-CHINESE_CHAR_START);				// Storage For 96 Characters
#else
	base = glGenLists(96);				// Storage For 96 Characters
#endif

	font = CreateFontW(	FONT_HEIGHT,							// Height Of Font
						0,								// Width Of Font
						0,								// Angle Of Escapement
						0,								// Orientation Angle
						FW_NORMAL,						// Font Weight
						FALSE,							// Italic
						FALSE,							// Underline
						FALSE,							// Strikeout
						GB2312_CHARSET,					// Character Set Identifier
						OUT_TT_PRECIS,					// Output Precision
						CLIP_DEFAULT_PRECIS,			// Clipping Precision
						ANTIALIASED_QUALITY,			// Output Quality
						FF_DONTCARE|DEFAULT_PITCH,		// Family And Pitch
						L"Courier New");					// Font Name

	oldfont = (HFONT)SelectObject(hDC, font);           // Selects The Font We Want
	wglUseFontBitmaps(hDC, 32, 96, base);				// Builds 96 Characters Starting At Character 32
#ifdef SHOW_CHINESE_CHAR
	wglUseFontBitmaps(hDC, CHINESE_CHAR_START, CHINESE_CHAR_END-CHINESE_CHAR_START, base+96);				// Builds 96 Characters Starting At Character 32
#endif
	SelectObject(hDC, oldfont);							// Selects The Font We Want
	DeleteObject(font);									// Delete The Font
}

GLvoid mvcon_kill_font(GLvoid)									// Delete The Font List
{
#ifdef SHOW_CHINESE_CHAR
	glDeleteLists(base, 96+CHINESE_CHAR_END-CHINESE_CHAR_START);							// Delete All 96 Characters
#else
	glDeleteLists(base, 96);							// Delete All 96 Characters
#endif
}

static GLvoid glPrint(float x, float y, const wchar_t *fmt, ...)					// Custom GL "Print" Routine
{
	glColor3f(1.0f, 1.0f, 1.0f);
	glRasterPos2f(x, y);
	wchar_t		text[256];								// Holds Our String
	va_list		ap;										// Pointer To List Of Arguments

	if (fmt == NULL)									// If There's No Text
		return;											// Do Nothing

	va_start(ap, fmt);									// Parses The String For Variables
	    vswprintf(text, fmt, ap);						// And Converts Symbols To Actual Numbers
	va_end(ap);											// Results Are Stored In Text
#ifdef SHOW_CHINESE_CHAR
	for(int i=0; i<arf_io_strlen_w(text); i++)
	{
		if(text[i]>0xff)//Chinese char
		{
			//ARF_Trace("char=0x%x\n",text[i]);
			text[i] = text[i]-CHINESE_CHAR_START+32+96;
		}
	}
#endif
	glPushAttrib(GL_LIST_BIT);							// Pushes The Display List Bits
	glListBase(base - 32);								// Sets The Base Character to 32
	glCallLists(arf_io_strlen_w(text), GL_UNSIGNED_SHORT, text);	// Draws The Display List Text
	glPopAttrib();										// Pops The Display List Bits
}

static void save_matrix(void)
{
	glDisable(GL_DEPTH_TEST);							// Disables Depth Testing
	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	glPushMatrix();										// Store The Projection Matrix
	glLoadIdentity();									// Reset The Projection Matrix
	// Set Up An Ortho Screen
	glOrtho(0,TEXT_AREA_W,0,TEXT_AREA_H,-1,1);							
	glMatrixMode(GL_MODELVIEW);							// Select The Modelview Matrix
	glPushMatrix();										// Store The Modelview Matrix
	glLoadIdentity();									// Reset The Modelview Matrix
	glTranslated(0.f,0.f,0);								// Position The Text (0,0 - Bottom Left)
}
static void restore_matrix(void)
{
	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	glPopMatrix();										// Restore The Old Projection Matrix
	glMatrixMode(GL_MODELVIEW);							// Select The Modelview Matrix
	glPopMatrix();										// Restore The Old Projection Matrix
	glEnable(GL_DEPTH_TEST);							// Enables Depth Testing
}

const static  wchar_t *help_info[] =
{
	L"H     : Show/Hide help information",
	L"F1    : Fullsceen",
	L"F2    : Capture picture and depth image",
	L"F3    : Switch view point show",
	L"F5    : Move picture",
	L"Dir Arrow         : Rotate H/V",
	L"PgUp/PgDn         : Ratate clock-wise",
	L"Shift+Dir Arrow   : Move H/V",
	L"Shift+PgUp/PgDn   : Zoom in/out",
	L"Space             : Reset view point",
	L"ÓÒ¼ü×Ó²Ëµ¥",
	L"RButton Menu  : Output path",
	L"                View point",
	L"                Load 3d scene(*.scn)",
	L"                Load model(*.3dl)",
	L"                Import/Export camera param",
	0
};

void mvcon_show_info(int opt)
{
	if(opt>=2)
		return;
	save_matrix();
	float x=0, y=TEXT_AREA_H-FONT_HEIGHT;

	for(int i=0;opt==0?i<1:i>=0;i++)
	{
		const wchar_t *line = help_info[i];
		if(line==0)
			break;
		glPrint(x, y, line);
		y-=(FONT_HEIGHT+2);
	}

	restore_matrix();
}
