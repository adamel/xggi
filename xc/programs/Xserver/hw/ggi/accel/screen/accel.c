/* $Id: accel.c,v 1.19 2003/10/29 13:03:13 cegger Exp $
***************************************************************************

   X server for LibGGI - Graphics acceleration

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
#include "gcstruct.h"

#include "xggi.h"


/*
 * Ripped from hw/xfree86/accel/s3/s3blt.c
 */

static void
xggiFindOrdering(DrawablePtr pSrcDrawable, DrawablePtr pDstDrawable, GC *pGC,
		 int numRects, BoxPtr boxes, int srcx, int srcy,
		 int dstx, int dsty, unsigned int *ordering)
{
	int   i, j, y;
	int   xMax, yMin, yMax;

	/*
	 * If not the same drawable then order of move doesn't matter. Following
	 * assumes that boxes are sorted from top to bottom and left to right.
	 */
	if ((pSrcDrawable != pDstDrawable) &&
	    ((pGC->subWindowMode != IncludeInferiors) ||
	     (pSrcDrawable->type == DRAWABLE_PIXMAP) ||
	     (pDstDrawable->type == DRAWABLE_PIXMAP))) {
		for (i = 0; i < numRects; i++)
			ordering[i] = i;
	} else {	/* within same drawable, must sequence moves
			 * carefully! */
		if (dsty <= srcy) {	/* Scroll up or stationary vertical. Vertical
					 * order OK */
			if (dstx <= srcx) {	/* Scroll left or stationary horizontal.
						 * Horizontal order OK as well */
				for (i = 0; i < numRects; i++) {
					ordering[i] = i;
				}	/* for */
			} else {	/* scroll right. must reverse horizontal
					 * banding of rects. */
				for (i = 0, j = 1, xMax = 0; i < numRects; j = i + 1, xMax = i) {
					/* find extent of current horizontal band */
					y = boxes[i].y1;	/* band has this y coordinate */
					while ((j < numRects) && (boxes[j].y1 == y))
						j++;
					/* reverse the horizontal band in the output ordering */
					for (j--; j >= xMax; j--, i++)
						ordering[i] = j;
				}	/* for */
			}	/* if */
		} else {			/* Scroll down. Must reverse vertical
						 * banding. */
			if (dstx < srcx) {	/* Scroll left. Horizontal order OK. */
				for (i = numRects - 1, j = i - 1, yMin = i,
					     yMax = 0; i >= 0;
				     j = i - 1, yMin = i) {
					/* find extent of current horizontal
					   band */
					/* band has this y coordinate */
					y = boxes[i].y1;
					while ((j >= 0) && (boxes[j].y1 == y))
						j--;
					/* reverse the horizontal band in the
					   output ordering */
					for (j++; j <= yMin; j++, i--, yMax++) {
						ordering[yMax] = j;
					}	/* for */
				}	/* for */
			} else {
				/* Scroll right or horizontal stationary.
				 * Reverse horizontal order as well (if
				 * stationary, horizontal order can be
				 * swapped without penalty and this is faster
				 * to compute).
				 */
				for (i = 0, j = numRects - 1; i < numRects;
				     i++, j--)
				{
					ordering[i] = j;
				}	/* for */
			}	/* if */
		}	/* if */
	}	/* if */
}	/* xggiFindOrdering */


/*
 * xggiCopyWindow - accelerated replacement for cfbCopyWindow
 *
 * pWin->drawable.x/y contains the destination position
 * ptOldOrg contains the old position
 * prgnSrc is a region describing the part of the source to be moved
 *  (this is padded by one pixel at all four edges of a window?!?!?)
 *
 * I don't really understand this, BTW ;)
 *
 */
static void
xggiCopyWindow(WindowPtr pWin, DDXPointRec ptOldOrg, RegionPtr prgnSrc)
{
	RegionRec rgnDst;
	BoxPtr pboxOrig, pbox;
	int dx, dy;
	int i, nbox;
	unsigned int *ordering;
	GC    dummyGC;

	dummyGC.subWindowMode = ~(unsigned)IncludeInferiors;
    
	REGION_INIT(pWin->drawable.pScreen, &rgnDst, NullBox, 0);

	dx = ptOldOrg.x - pWin->drawable.x;
	dy = ptOldOrg.y - pWin->drawable.y;

	REGION_TRANSLATE(pWin->drawable.pScreen, prgnSrc, -dx, -dy);
	REGION_INTERSECT(pWin->drawable.pScreen, &rgnDst,
			 &pWin->borderClip, prgnSrc);

	pboxOrig = REGION_RECTS(&rgnDst);
	nbox = REGION_NUM_RECTS(&rgnDst);

	ordering = (unsigned int *)ALLOCATE_LOCAL(nbox * sizeof(unsigned int));

	if (ordering) {
		int scr = xggiGetScreenIdx(pWin->drawable.pScreen);

		xggiFindOrdering((DrawablePtr)pWin, (DrawablePtr)pWin,
				 &dummyGC, nbox, pboxOrig,
				 ptOldOrg.x, ptOldOrg.y,
				 pWin->drawable.x, pWin->drawable.y, ordering);
		ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);
		for (i = 0; i < nbox; i++) {
			pbox = &pboxOrig[ordering[i]];
			ggiCopyBox(MASTER_VISUAL_VIS(scr),
				   pbox->x1 + dx, pbox->y1 + dy,
				   pbox->x2 - pbox->x1, pbox->y2 - pbox->y1,
				   pbox->x1, pbox->y1);
		}	/* for */
		ggiFlush(MASTER_VISUAL_VIS(scr));
		if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
				       GGI_ACTYPE_WRITE | GGI_ACTYPE_READ)
		    != 0)
		{
			FatalError("Unable to re-acquire DirectBuffer\n");
		}	/* if */
		DEALLOCATE_LOCAL(ordering);
	}	/* if */

	REGION_UNINIT(pWin->drawable.pScreen, &rgnDst);
}	/* xggiCopyWindow */



/*
 * xggiGetImage - accelerated replacement for cfbGetImage
 *
 */
static void xggiGetImage(DrawablePtr pDrawable,
			int sx, int sy, int w, int h,
			unsigned int format,
			unsigned long planeMask,
			char *pdstLine)
{
	int scr;
	PixmapPtr pPixmap;

	if (!cfbDrawableEnabled(pDrawable)) return;

	scr = xggiGetScreenIdx(pDrawable->pScreen);

	/* We can only accelerate GXcopy until
	 * libggiblt is available. *sigh*
	 */
	if ((planeMask == GXcopy) && (format == ZPixmap)) {
		BoxRec box;
		RegionRec rgnDst;

		pPixmap = GetScratchPixmapHeader(pDrawable->pScreen, w, h,
			pDrawable->depth, pDrawable->bitsPerPixel,
			PixmapBytePad(w,pDrawable->depth), (pointer)pdstLine);
		if (!pPixmap)
			return;

		box.x1 = 0;
		box.y1 = 0;
		box.x2 = w;
		box.y2 = h;
		REGION_INIT(pScreen, &rgnDst, &box, 1);
		ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);
		ggiGetBox(MASTER_VISUAL_VIS(scr),
			sx + pDrawable->x, sy + pDrawable->y,
			w, h, (void *)pdstLine);
		ggiFlush(MASTER_VISUAL_VIS(scr));
		if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
				       GGI_ACTYPE_WRITE | GGI_ACTYPE_READ) != 0)
		{
			FatalError("Unable to re-acquire DirectBuffer\n");
		}	/* if */

		REGION_UNINIT(pScreen, &rgnDst);
		FreeScratchPixmapHeader(pPixmap);
		return;
	}	/* if */

	/* Do XYPixmap and planeMask != GXcopy unaccelerated
	 */

	if (SCREEN_SCRIDX(scr) > 0) {
		SCREEN_SCRBACKUP(scr)->GetImage(pDrawable, sx, sy, w, h,
					format, planeMask, pdstLine);
	} else {
		SCREEN_SCR(scr)->GetImage(pDrawable, sx, sy, w, h,
					format, planeMask, pdstLine);
	}	/* if */

}	/* xggiGetImage */


#if 0	/* Disabled, because it causes a crash */
/*
 * xggiGetSpans - accelerated replacement for cfbGetSpans
 *
 */
static void xggiGetSpans(
		DrawablePtr pDrawable,	/* drawable from which to get bits */
		int wMax,		/* largest value of all *pwidths */
		DDXPointPtr ppt,	/* points to start copying from */
		int *pwidth,		/* list of number of bits to copy */
		int nspans,		/* number of scanlines to copy */
		char *pchardstStart	/* where to put the bits */
		)
{
	int scr;
	int w;
	int left, top, right, bottom;

	scr = xggiGetScreenIdx(pDrawable->pScreen);

	ggiGetGCClipping(MASTER_VISUAL_VIS(scr),
			&left, &top, &right, &bottom);

	while (nspans--) {
		w = MIN(ppt->x + *pwidth, right) - ppt->x;

		ggiGetHLine(MASTER_VISUAL_VIS(scr),
				ppt->x, ppt->y, w,
				(void *)pchardstStart);
		pchardstStart += w;
		pwidth++;
		ppt++;
	}	/* while */

	return;
}	/* cfbGetSpans */
#endif


/*
 * xggiPaintWindow - accelerated replacement for cfbPaintWindow
 *
 */
static void xggiPaintWindow(WindowPtr pWin, RegionPtr prgn, int what)
{
	int scr;
	ScreenPtr pScreen = pWin->drawable.pScreen;
	int nBox = REGION_NUM_RECTS(prgn);
	BoxPtr pBox = REGION_RECTS(prgn);
	int fg = -1;
	PixmapPtr pPix = NULL;
	cfbPrivWin *pPrivWin;
             
	pPrivWin = cfbGetWindowPrivate(pWin);

	scr = xggiGetScreenIdx(pScreen);

	switch (what) {
	case PW_BACKGROUND:
		switch(pWin->backgroundState) {
		case None: return;
		case ParentRelative:
			do {
				pWin = pWin->parent;
			} while(pWin->backgroundState == ParentRelative);
			(*pWin->drawable.pScreen->PaintWindowBackground)(pWin, prgn, what);
			return;
		case BackgroundPixel:
			fg = pWin->background.pixel;
			break;
		case BackgroundPixmap:
			pPix = pWin->background.pixmap;
			break;
		}	/* switch */
		break;
	case PW_BORDER:
		if (pWin->borderIsPixel) {
			fg = pWin->border.pixel;
		} else {	/* pixmap */
			pPix = pWin->border.pixmap;
		}	/* if */
		break;
	default:
		return;
	}

#if 0	/* Too many small boxes are significantly slower than software rendering */
	if (!pPix) {
		ggi_pixel oldfg;

		ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);
		ggiGetGCForeground(MASTER_VISUAL_VIS(scr), &oldfg);
		ggiSetGCForeground(MASTER_VISUAL_VIS(scr), (ggi_pixel)(fg));

		while (nBox--) {
			ggiDrawBox(MASTER_VISUAL_VIS(scr),
				pBox->x1, pBox->y1, pBox->x2 - pBox->x1,
				pBox->y2 - pBox->y1);
			pBox++;
		}	/* while */

		ggiSetGCForeground(MASTER_VISUAL_VIS(scr), oldfg);
		ggiFlush(MASTER_VISUAL_VIS(scr));

		if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
				       GGI_ACTYPE_WRITE | GGI_ACTYPE_READ) != 0)
		{
			FatalError("Unable to re-acquire DirectBuffer\n");
		}	/* if */
		return;

	} else if (pPix->drawable.type == DRAWABLE_PIXMAP) {
#else
	if ((!pPix) || (pPix->drawable.type == DRAWABLE_PIXMAP)) {
#endif

		switch (SCREEN_ROOTDEPTH(scr)) {
		case 1:
			mfbPaintWindow(pWin, prgn, what);
			break;
		case 8:
			cfbPaintWindow(pWin, prgn, what);
			break;
		case 15:
		case 16:
			cfb16PaintWindow(pWin, prgn, what);
			break;
		case 24:
		case 32:
			if (MASTER_VISUAL_BPP(scr) == 24) {
				cfb24PaintWindow(pWin, prgn, what);
			} else {
				cfb32PaintWindow(pWin, prgn, what);
			}	/* if */
			break;
		}	/* switch */
		return;

	} else if (pPix->drawable.bitsPerPixel == MASTER_VISUAL_BPP(scr)) {

		int x, y, phaseY, phaseX, phaseXB, height, width, blit_w;
		int xorg, yorg;
		int pHeight = pPix->drawable.height;
		int pWidth = pPix->drawable.width;
		unsigned char *pSrc;
		int srcwidth = pPix->devKind;

		WindowPtr pBgWin = pWin;

		if (what == PW_BORDER) {
			for (pBgWin = pWin;
				pBgWin->backgroundState == ParentRelative;
				pBgWin = pBgWin->parent);
		}	/* if */

		xorg = pBgWin->drawable.x;
		yorg = pBgWin->drawable.y;

#ifdef PANORAMIX
		if (!noPanoramiXExtension) {
			int index = pScreen->myNum;
			if (WindowTable[index] == pBgWin) {
				xorg -= panoramiXdataPtr[index].x;
				yorg -= panoramiXdataPtr[index].y;
			}	/* if */
		}	/* if */
#endif

		ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);

		while (nBox--) {
			x = pBox->x1;
			y = pBox->y1;
			phaseY = (pBox->y1 - yorg) % pHeight;
			if (phaseY < 0) phaseY += pHeight;
			phaseX = (x - xorg) % pWidth;
			pSrc = (unsigned char *)pPix->devPrivate.ptr +
				phaseX * pPix->drawable.bitsPerPixel / 8;
			if (phaseX < 0) phaseX += pWidth;
			height = pBox->y2 - pBox->y1;
			width = pBox->x2 - x;

			while(1) {
				int ch = height, cp = phaseY, cy = y;
    
				blit_w = pWidth - phaseX;
				if (blit_w > width) blit_w = width;

				while (ch > 0) {
					int h = MIN(pHeight - cp, ch);
        
					ggiPutBox(MASTER_VISUAL_VIS(scr),
						x, cy, blit_w, h,
						(void *)(pSrc + cp * srcwidth));

					cy += h;
					ch -= h;
					cp = 0;
				}	/* while */
        
				width -= blit_w; 
				if (!width) break;
				x += blit_w;
				phaseX = (phaseX + blit_w) % pWidth;
				phaseXB = phaseX * pPix->drawable.bitsPerPixel / 8;
			}	/* while */
			pBox++;
		}	/* while */
		ggiFlush(MASTER_VISUAL_VIS(scr));

		if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
				       GGI_ACTYPE_WRITE | GGI_ACTYPE_READ) != 0)
		{
			FatalError("Unable to re-acquire DirectBuffer\n");
		}	/* if */
		return;
	}	/* if */

#ifdef XGGI_DEBUG
	fprintf(stderr, "xggiPaintWindow: unhandled case found!\n");
#endif
	return;

}	/* xggiPaintWindow */



/*
 * xggiAccelInit
 *
 */
Bool xggiAccelInit(int scr)
{
	ScreenPtr pScreen;
	XGGIScreenBackupPtr pBackup;


#ifdef XGGI_DEBUG
	ErrorF("scr: %d, depth: %d, bpp:%d\n",
		scr, SCREEN_DEPTH(scr), SCREEN_BPP(scr));
#endif

	pScreen = SCREEN_SCR(scr);
	pBackup = SCREEN_SCRBACKUP(scr);

	pScreen->CopyWindow = xggiCopyWindow;
	pScreen->GetImage = xggiGetImage;
	pScreen->CreateGC = xggiCreateGC;

	pScreen->PaintWindowBackground = xggiPaintWindow;
	pScreen->PaintWindowBorder = xggiPaintWindow;

	xggiAccelInitBackingStore(scr);


	switch (SCREEN_ROOTDEPTH(scr)) {
	case 1:
		pBackup->GetImage = mfbGetImage;
		pBackup->CreateGC = mfbCreateGC;
		pBackup->PaintWindowBackground = mfbPaintWindow;
		pBackup->PaintWindowBorder = mfbPaintWindow;

		pScreen->GetSpans = mfbGetSpans;
		if (!mfbAllocatePrivates(pScreen, NULL, NULL)) {
			ErrorF("mfbAllocatePrivates failed\n");
			return FALSE;
		}	/* if */
		pScreen->CreateWindow = mfbCreateWindow;
		pScreen->DestroyWindow = mfbDestroyWindow;
		pScreen->PositionWindow = mfbPositionWindow;
		pScreen->ChangeWindowAttributes = mfbChangeWindowAttributes;
		pScreen->RealizeWindow = mfbMapWindow;
		pScreen->UnrealizeWindow = mfbUnmapWindow;
		pScreen->CreatePixmap = mfbCreatePixmap;
		pScreen->DestroyPixmap = mfbDestroyPixmap;
		mfbRegisterCopyPlaneProc(pScreen, mfbCopyPlane);

		pScreen->CloseScreen = mfbCloseScreen;
		break;
	case 8:
		pBackup->GetImage = cfbGetImage;
		pBackup->CreateGC = cfbCreateGC;
		pBackup->PaintWindowBackground = cfbPaintWindow;
		pBackup->PaintWindowBorder = cfbPaintWindow;

		pScreen->GetSpans = cfbGetSpans;
		if (!cfbAllocatePrivates(pScreen, NULL, NULL)) {
			ErrorF("cfbAllocatePrivates failed\n");
			return FALSE;
		}	/* if */
		pScreen->CreateWindow = cfbCreateWindow;
		pScreen->DestroyWindow = cfbDestroyWindow;
		pScreen->PositionWindow = cfbPositionWindow;
		pScreen->ChangeWindowAttributes = cfbChangeWindowAttributes;
		pScreen->RealizeWindow = cfbMapWindow;
		pScreen->UnrealizeWindow = cfbUnmapWindow;
		pScreen->CreatePixmap = cfbCreatePixmap;
		pScreen->DestroyPixmap = cfbDestroyPixmap;
		mfbRegisterCopyPlaneProc(pScreen, cfbCopyPlane);

		pScreen->CloseScreen = cfbCloseScreen;
		break;
	case 15:
	case 16:
		pBackup->GetImage = cfb16GetImage;
		pBackup->CreateGC = cfb16CreateGC;
		pBackup->PaintWindowBackground = cfb16PaintWindow;
		pBackup->PaintWindowBorder = cfb16PaintWindow;

		pScreen->GetSpans = cfb16GetSpans;
		if (!cfb16AllocatePrivates(pScreen, NULL, NULL)) {
			ErrorF("cfb16AllocatePrivates failed\n");
			return FALSE;
		}	/* if */
		pScreen->CreateWindow = cfb16CreateWindow;
		pScreen->DestroyWindow = cfb16DestroyWindow;
		pScreen->PositionWindow = cfb16PositionWindow;
		pScreen->ChangeWindowAttributes = cfb16ChangeWindowAttributes;
		pScreen->RealizeWindow = cfb16MapWindow;
		pScreen->UnrealizeWindow = cfb16UnmapWindow;
		pScreen->CreatePixmap = cfb16CreatePixmap;
		pScreen->DestroyPixmap = cfb16DestroyPixmap;
		mfbRegisterCopyPlaneProc(pScreen, cfb16CopyPlane);

		pScreen->CloseScreen = cfb16CloseScreen;
#if 0
		pScreen->CreateScreenResources = cfb16CreateScreenResources;
#endif   
		break;
	case 24:
	case 32:
		if (MASTER_VISUAL(scr).bitsPerPixel == 24) {
			pBackup->GetImage = cfb24GetImage;
			pBackup->CreateGC = cfb24CreateGC;
			pBackup->PaintWindowBackground = cfb24PaintWindow;
			pBackup->PaintWindowBorder = cfb24PaintWindow;

			pScreen->GetSpans = cfb24GetSpans;
			if (!cfb24AllocatePrivates(pScreen, NULL, NULL)) {
				ErrorF("cfb24AllocatePrivates failed\n");
				return FALSE;
			}	/* if */
			pScreen->CreateWindow = cfb24CreateWindow;
			pScreen->DestroyWindow = cfb24DestroyWindow;
			pScreen->PositionWindow = cfb24PositionWindow;
			pScreen->ChangeWindowAttributes
				= cfb24ChangeWindowAttributes;
			pScreen->RealizeWindow = cfb24MapWindow;
			pScreen->UnrealizeWindow = cfb24UnmapWindow;
			pScreen->CreatePixmap = cfb24CreatePixmap;
			pScreen->DestroyPixmap = cfb24DestroyPixmap;
			mfbRegisterCopyPlaneProc(pScreen, cfb24CopyPlane);

			pScreen->CloseScreen = cfb24CloseScreen;
#if 0
			pScreen->CreateScreenResources
				= cfb24CreateScreenResources;
#endif
		} else {
			pBackup->GetImage = cfb32GetImage;
			pBackup->CreateGC = cfb32CreateGC;
			pBackup->PaintWindowBackground = cfb32PaintWindow;
			pBackup->PaintWindowBorder = cfb32PaintWindow;

			pScreen->GetSpans = cfb32GetSpans;
			if (!cfb32AllocatePrivates(pScreen, NULL, NULL)) {
				ErrorF("cfb32AllocatePrivates failed\n");
				return FALSE;
			}	/* if */
			pScreen->CreateWindow = cfb32CreateWindow;
			pScreen->DestroyWindow = cfb32DestroyWindow;
			pScreen->PositionWindow = cfb32PositionWindow;
			pScreen->ChangeWindowAttributes
				= cfb32ChangeWindowAttributes;
			pScreen->RealizeWindow = cfb32MapWindow;
			pScreen->UnrealizeWindow = cfb32UnmapWindow;
			pScreen->CreatePixmap = cfb32CreatePixmap;
			pScreen->DestroyPixmap = cfb32DestroyPixmap;
			mfbRegisterCopyPlaneProc(pScreen, cfb32CopyPlane);

			pScreen->CloseScreen = cfb32CloseScreen;
#if 0
			pScreen->CreateScreenResources
				= cfb32CreateScreenResources;
#endif
		}	/* if */
		break;

	default:
		FatalError("root depth %d not supported\n",
			SCREEN_ROOTDEPTH(scr));
	}	/* switch */


	pScreen->CreateColormap = cfbInitializeColormap;
	pScreen->DestroyColormap = (DestroyColormapProcPtr)NoopDDA;
	if (SCREEN_ROOTDEPTH(scr) == 1) {
		pScreen->ResolveColor = mfbResolveColor;
	} else {
		pScreen->ResolveColor = cfbResolveColor;
	}	/* if */
	pScreen->BitmapToRegion = mfbPixmapToRegion;

	return TRUE;
}	/* xggiAccelInit */
