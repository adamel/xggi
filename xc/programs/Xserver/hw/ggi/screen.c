/* $Id: screen.c,v 1.6 2003/10/16 19:49:14 cegger Exp $
***************************************************************************

   X server for LibGGI - screen implementation

   Copyright (C) 1997	   Michael Krause	[rawstyle@ms.demo.org]
   Copyright (C) 1998-1999 Marcus Sundberg	[marcus@ggi-project.org]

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

#define PSZ 8
#include <ggi/gg.h>

#include "mi.h"
#include "cfb.h"
#include "cfb16.h"
#include "cfb24.h"
#include "cfb32.h"

#include "scrnintstr.h"
#include "mibstore.h"
#include "gcstruct.h"

#include "xggi.h"
#include "xggi_misc.h"


static unsigned long mask2offset(unsigned long mask)
{
	int i;
	
	for (i = 0; (mask & 1) == 0; i++) {
		mask >>= 1;
	}
	
	return i;
}


static void reset_xggiscreen(int i)
{
	SCREEN(i).ptrbuttons = DEFAULT_PTRBUTTONS;
	SCREEN(i).numvisuals = 0;
	SCREEN(i).visuals = NULL;

	SCREEN_SCR(i) = NULL;
	SCREEN_BACKBUFFER(i) = NULL;
	SCREEN_ISMAPPED(i) = 1;

	SCREEN_GC(i) = NULL;

	return;
}


int xggiScreenAlloc(int numvisuals)
{
	int i;

	xggiScreens = safe_alloc(sizeof(struct xggiScreenInfo)
				* xggiInfo.numscreens);

	for (i = 0; i < xggiInfo.numscreens; i++) {
		reset_xggiscreen(i);
		xggiVisualAlloc(&SCREEN(i), numvisuals);
	}

	return 0;
}


int xggiScreenFree(void)
{
	int i;

	if (xggiScreens == NULL) {
		ErrorF("BUG: xggiScreenFree() called multiple times!\n");
	}

	for (i = 0; i < xggiInfo.numscreens; i++) {
		xggiVisualFree(&(SCREEN(i)));
	}

	xfree(xggiScreens);
	xggiScreens = NULL;
	xggiInfo.numscreens = xggiInfo.rows = xggiInfo.columns = 0;

	return 0;
}


/*
 * xggiScreenInit
 *
 */
#if 0
extern int miBSFuncRec mfbBSFuncRec, cfbBSFuncRec, cfb16BSFuncRec;
extern int miBSFuncRec cfb24BSFuncRec, cfb32BSFuncRec;
#endif

Bool xggiScreenInit(ScreenPtr pScreen, pointer pbits,
		int xsize, int ysize, int dpix, int dpiy, int width)
{
	VisualPtr visuals;
	DepthPtr depths;
	int nvisuals;
	int ndepths;
	int rootdepth = 0;
	VisualID defaultVisual;
	int bitsPerRGB;
	int	i;
	Bool Rstatus;
	VisualPtr visual;
	pointer oldDevPrivate = 0;
	int scr;

	scr = xggiGetScreenIdx(pScreen);

#ifdef XGGI_DEBUG
	ErrorF("scr: %d, depth: %d, bpp:%d\n", scr,
		MASTER_VISUAL_DEPTH(scr),
		MASTER_VISUAL_BPP(scr));
#endif

	switch (MASTER_VISUAL_DEPTH(scr)) {
	case 8:
		bitsPerRGB = 8;
		break;
	case 15:
		bitsPerRGB = 5;
		break;
	case 16:
		bitsPerRGB = 6;
		break;
	default:
		bitsPerRGB = 8;
		break;
	}

	if (MASTER_VISUAL_BPP(scr) > 8) {
		if (!cfbSetVisualTypes(MASTER_VISUAL_DEPTH(scr),
				       1 << TrueColor, bitsPerRGB))
		{
			ErrorF("cfbSetVisualTypes failed\n");
			return FALSE;
		}
	}
	if (!cfbInitVisuals(&visuals, &depths, &nvisuals, 
			    &ndepths, &rootdepth, &defaultVisual,
			    1U << (MASTER_VISUAL_BPP(scr) - 1),
			    bitsPerRGB))
	{
		ErrorF("cfbInitVisuals failed\n");
		return FALSE;
	}

	SCREEN_ROOTDEPTH(scr) = rootdepth;

#ifdef XGGI_DEBUG
	ErrorF("rootdepth: %d\n", SCREEN_ROOTDEPTH(scr));
#endif

	if (SCREEN_ROOTDEPTH(scr) > 8) {
		for (i = 0, visual = visuals; i < nvisuals; i++, visual++) {
			if (visual->class == DirectColor
			    || visual->class == TrueColor) {
#define PIXFMT(scr)	(MASTER_VISUAL(scr).dbuf->buffer.plb.pixelformat)
				visual->redMask = PIXFMT(scr)->red_mask;
				visual->greenMask = PIXFMT(scr)->green_mask;
				visual->blueMask = PIXFMT(scr)->blue_mask;
#undef PIXFMT
				visual->offsetRed
					= mask2offset(visual->redMask);
				visual->offsetGreen
					= mask2offset(visual->greenMask);
				visual->offsetBlue
					= mask2offset(visual->blueMask);
			}
		}
	}

	if (scr == 0) {
		cfbWindowPrivateIndex = cfbGCPrivateIndex = -1;
	}
	pScreen->defColormap = FakeClientID(0);
	pScreen->whitePixel = (Pixel) 1;
	pScreen->blackPixel = (Pixel) 0;
	pScreen->QueryBestSize = mfbQueryBestSize;
	pScreen->RealizeFont = mfbRealizeFont;
	pScreen->UnrealizeFont = mfbUnrealizeFont;


	xggiAccelInit(pScreen, scr);


	if (SCREEN_ROOTDEPTH(scr) != 8) {
		oldDevPrivate = pScreen->devPrivate;
	}

	Rstatus = miScreenInit(pScreen, pbits, xsize, ysize, dpix, dpiy, width,
			       SCREEN_ROOTDEPTH(scr), ndepths, depths, defaultVisual,
			       nvisuals, visuals);

	switch (SCREEN_ROOTDEPTH(scr)) {
	case 1:
		pScreen->CloseScreen = mfbCloseScreen;
		break;
	case 8:
		pScreen->CloseScreen = cfbCloseScreen;
		break;
	case 15:
	case 16:
		pScreen->CloseScreen = cfb16CloseScreen;
#if 0
		pScreen->CreateScreenResources = cfb16CreateScreenResources;
		pScreen->devPrivates[cfb16ScreenPrivateIndex].ptr
			= pScreen->devPrivate;
		pScreen->devPrivate = oldDevPrivate;
#endif
		break;
	case 24:
	case 32:
		if (MASTER_VISUAL_BPP(scr) == 24) {
			pScreen->CloseScreen = cfb24CloseScreen;
#if 0
			pScreen->CreateScreenResources
				= cfb24CreateScreenResources;
			pScreen->devPrivates[cfb24ScreenPrivateIndex].ptr
				= pScreen->devPrivate;
			pScreen->devPrivate = oldDevPrivate;
#endif
		} else {
			pScreen->CloseScreen = cfb32CloseScreen;
#if 0
			pScreen->CreateScreenResources 
				= cfb32CreateScreenResources;
			pScreen->devPrivates[cfb32ScreenPrivateIndex].ptr
				= pScreen->devPrivate;
			pScreen->devPrivate = oldDevPrivate;
#endif
		}
		break;
	}
	
	return Rstatus;
}




int xggiGetScreenIdx(ScreenPtr screen)
{
	int i;

	for (i = 0; i < xggiInfo.numscreens; i++) {
		if (SCREEN_SCR(i) == screen) return i;
	}

#if 0	/* What's this? */
	*((uint32*)0) = 43;
#endif
	FatalError("Tried to operate on invalid screen\n");

	/* Never reached */
	return -1; 
}

