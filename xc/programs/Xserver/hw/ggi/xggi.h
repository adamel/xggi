/*
***************************************************************************

   X server for LibGGI - Basic definitions

   Copyright (C) 1998-2000 Marcus Sundberg	[marcus@ggi-project.org]

   Permission is hereby granted, free of charge, to any person obtaining a
   copy of this software and associated documentation files (the "Software"),
   to deal in the Software without restriction, including without limitation
   the rights to use, copy, modify, merge, publish, distribute, sublicense,
   and/or sell copies of the Software, and to permit persons to whom the
   Software is furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
   THE AUTHOR(S) BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

***************************************************************************
*/

#ifndef _XGGI_H
#define _XGGI_H

#include <ggi/gg.h>
#include <ggi/ggi.h>

#include "mipointer.h"


#define DEFAULT_PTRBUTTONS	5

struct xggiGlobalInfo {
	int numscreens;
	int rows, columns;	/* Screen layout */
	int allowzap;
	int ctrlalt_vtswitch;
	int newvt;
};


struct xggiVisualInfo {
	ggi_visual_t vis;
	int width;
	int height;
	int depth;
	int stride;
	int bitsPerPixel;

	const ggi_directbuffer *dbuf;
	char *pfbMemory;

	ggi_mode mode;
	VisualID visualid;
};

struct xggiScreenInfo {
	uint32 ptrbuttons;
	int rootdepth;

	ScreenPtr screen;
	PixmapPtr backbuffer;
	int ismapped;

	int numvisuals;
	VisualID defaultVisual;
	struct xggiVisualInfo *visuals;

	GCPtr GC;
};



extern struct xggiGlobalInfo xggiInfo;
extern struct xggiScreenInfo *xggiScreens;


#define SCREEN(scr)			(xggiScreens[scr])
#define SCREEN_SCR(scr)			(SCREEN(scr).screen)
#define SCREEN_BACKBUFFER(scr)		(SCREEN(scr).backbuffer)
#define SCREEN_ISMAPPED(scr)		(SCREEN(scr).ismapped)
#define SCREEN_VIS(scr, visnr)		(SCREEN(scr).visuals[visnr])
#define SCREEN_ROOTDEPTH(scr)		(SCREEN(scr).rootdepth)

#define SCREEN_GC(scr)			SCREEN(scr).GC
#define SCREEN_GC_FUNCS(scr)		SCREEN_GC(scr)->funcs
#define SCREEN_GC_OPS(scr)		SCREEN_GC(scr)->ops
#define SCREEN_GC_FUNC			SCREEN_GC_FUNCS
#define SCREEN_GC_OP			SCREEN_GC_OPS



#define VISUAL(scr, visnr)		(SCREEN_VIS(scr, visnr))
#define VISUAL_ID(scr, visnr)		(SCREEN_VIS(scr, visnr).visualid)
#define VISUAL_WIDTH(scr, visnr)	(SCREEN_VIS(scr, visnr).width)
#define VISUAL_HEIGHT(scr, visnr)	(SCREEN_VIS(scr, visnr).height)
#define VISUAL_DEPTH(scr, visnr)	(SCREEN_VIS(scr, visnr).depth)
#define VISUAL_STRIDE(scr, visnr)	(SCREEN_VIS(scr, visnr).stride)
#define VISUAL_VIS(scr, visnr)		(SCREEN_VIS(scr, visnr).vis)
#define VISUAL_BPP(scr, visnr)		(SCREEN_VIS(scr, visnr).bitsPerPixel)
#define VISUAL_MODE(scr, visnr)		(SCREEN_VIS(scr, visnr).mode)
#define VISUAL_SCREEN(scr, visnr)	(SCREEN_SCR(scr))
#define VISUAL_BACKBUFFER(scr, visnr)	(SCREEN_BACKBUFFER(scr))
#define VISUAL_ISMAPPED(scr, visnr)	(SCREEN_ISMAPPED(scr))


#define MASTER_SCREEN_NR		(0)
#define MASTER_VISUAL_NR		(0)
#define MASTER_SCREEN			SCREEN(MASTER_SCREEN_NR)
#define MASTER_VISUAL(scr)		VISUAL(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_SCREEN(scr)	VISUAL_SCREEN(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_ID(src)		VISUAL_ID(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_WIDTH(scr)	VISUAL_WIDTH(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_HEIGHT(scr)	VISUAL_HEIGHT(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_DEPTH(scr)	VISUAL_DEPTH(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_STRIDE(scr)	VISUAL_STRIDE(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_VIS(scr)		VISUAL_VIS(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_BPP(scr)		VISUAL_BPP(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_MODE(scr)		VISUAL_MODE(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_BACKBUFFER(scr)	VISUAL_BACKBUFFER(scr, MASTER_VISUAL_NR)
#define MASTER_VISUAL_ISMAPPED(scr)	VISUAL_ISMAPPED(scr, MASTER_VISUAL_NR)



#define TVAL2TIME(tv)	((tv).tv_sec*1000 + (tv).tv_usec/1000)

#ifndef MIN
#define MIN(a,b)	((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a,b)	((a) > (b) ? (a) : (b))
#endif


/* accel */
Bool xggiAccelInit(ScreenPtr pScreen, int scr);

/* accel_bs */
Bool xggiAccelInitBackingStore(ScreenPtr pScreen);

/* accel_gc */
Bool xggiAccelSetupGC(int scr, GCPtr pGC);


/* gc */
GCPtr xggiAllocateGC(int scr);
GCPtr xggiCloneGC(int scr, GCPtr pGC);

Bool xggiCreateGC(GCPtr pGC);


/* screen */
int xggiScreenAlloc(int numvisuals);
int xggiScreenFree(void);
Bool xggiScreenInit(ScreenPtr pScreen, pointer pbits,
			int xsize, int ysize, int dpix, int dpiy, int width);
int xggiGetScreenIdx(ScreenPtr screen);



/* visual */
int xggiVisualAlloc(struct xggiScreenInfo *screen, int numvisuals);
int xggiVisualFree(struct xggiScreenInfo *screen);
int xggiGetVisualIdx(int scr, VisualID visualid);


/* Input */
void xggiQueueKeyboardEvent(ggi_event *ev);
int xggiKeybdProc(DeviceIntPtr pDevice, int onoff);


/* display */
void xggiMapDisplay(void);
void xggiUnmapDisplay(void);


#endif /* _XGGI_H */
