/* $Id: accel.c,v 1.18 2003/10/27 22:30:07 cegger Exp $
***************************************************************************

   X server for LibGGI - GC (graphics context) acceleration

   Copyright (C) 1997      Michael Krause	[rawstyle@ms.demo.org]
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
#include "xggi_misc.h"
#include "xggi_struct.h"


static void xggiPutImage(DrawablePtr pDrawable,
		     GCPtr pGC, int depth,
		     int x, int y,
		     int w, int h,
		     int leftPad, int format,
		     char *pBits)
{
	int scr;

	scr = xggiGetScreenIdx(pGC->pScreen);

	if ((pGC->alu == GXcopy) && (format == ZPixmap)) {
		ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);

		ggiPutBox(MASTER_VISUAL_VIS(scr),
			  x + pDrawable->x, y + pDrawable->y,
			  w, h, (void *) (pBits));
		ggiFlush(MASTER_VISUAL_VIS(scr));
		if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
				 GGI_ACTYPE_WRITE | GGI_ACTYPE_READ) != 0) {
			FatalError("Unable to re-acquire DirectBuffer\n");
		}	/* if */
		return;
	}	/* if */
	GCBACKUP_OPS(scr, pGC)->PutImage(pDrawable,
		pGC, depth, x, y, w, h,
		leftPad, format, pBits);

	return;
}	/* xggiPutImage */


#if 0
static RegionPtr xggiCopyArea(
	     DrawablePtr pSrcDrawable,
	     DrawablePtr pDstDrawable,
	     GCPtr pGC,
	     int srcx, int srcy,
	     int width, int height,
	     int dstx, int dsty)
{
	int scr;
	RegionPtr prgnSrcClip = NULL;	/* may be a new region, or
					 * just a copy */
	Bool freeSrcClip = FALSE;

	RegionPtr       prgnExposed;
	RegionRec       rgnDst;
	DDXPointPtr     pptSrc;
	register DDXPointPtr ppt;
	register BoxPtr pbox;
	int             i;
	register int    dx;
	register int    dy;
	xRectangle      origSource;
	DDXPointRec     origDest;
	int             numRects;
	BoxRec          fastBox;

	int             fastClip = 0;	/* for fast clipping with pixmap
					 * source */
	int             fastExpose = 0;	/* for fast exposures with pixmap
					 * source */

	origSource.x = srcx;
	origSource.y = srcy;
	origSource.width = width;
	origSource.height = height;
	origDest.x = dstx;
	origDest.y = dsty;


	if (pGC->alu != GXcopy) {
		prgnExposed = GCBACKUP_OPS(scr, pGC)->CopyArea(
					pSrcDrawable, pDstDrawable,
					pGC, srcx, srcy, width, height,
					dstx, dsty);
		return prgnExposed;
	}			/* if */

	if ((pSrcDrawable != pDstDrawable) &&
	    pSrcDrawable->pScreen->SourceValidate) {
		(*pSrcDrawable->pScreen->SourceValidate)
			(pSrcDrawable, srcx, srcy, width, height);
	}
	scr = xggiGetScreenIdx(pGC->pScreen);

	srcx += pSrcDrawable->x;
	srcy += pSrcDrawable->y;

	/* clip the source */

	if (pSrcDrawable->type == DRAWABLE_PIXMAP) {
		if ((pSrcDrawable == pDstDrawable) &&
		    (pGC->clientClipType == CT_NONE)) {
			prgnSrcClip = cfbGetCompositeClip(pGC);
		} else {
			fastClip = 1;
		}
	} else {
		if (pGC->subWindowMode == IncludeInferiors) {
			/*
	                 * XGGI DDX empties the border clip when the
	                 * VT is inactive
	                 */
			if (!((WindowPtr) pSrcDrawable)->parent &&
			    REGION_NOTEMPTY(pSrcDrawable->pScreen,
				 &((WindowPtr) pSrcDrawable)->borderClip)) {
				/*
		                 * special case bitblt from root window in
		                 * IncludeInferiors mode; just like from a pixmap
		                 */
				fastClip = 1;
			} else if ((pSrcDrawable == pDstDrawable) &&
				   (pGC->clientClipType == CT_NONE)) {
				prgnSrcClip = cfbGetCompositeClip(pGC);
			} else {
				prgnSrcClip = NotClippedByChildren((WindowPtr) pSrcDrawable);
				freeSrcClip = TRUE;
			}
		} else {
			prgnSrcClip = &((WindowPtr) pSrcDrawable)->clipList;
		}
	}

	fastBox.x1 = srcx;
	fastBox.y1 = srcy;
	fastBox.x2 = srcx + width;
	fastBox.y2 = srcy + height;


	/* Don't create a source region if we are doing a fast clip */
	if (fastClip) {
		fastExpose = 1;
		/*
	         * clip the source; if regions extend beyond the source size,
	         * make sure exposure events get sent
	         */
		if (fastBox.x1 < pSrcDrawable->x) {
			fastBox.x1 = pSrcDrawable->x;
			fastExpose = 0;
		}
		if (fastBox.y1 < pSrcDrawable->y) {
			fastBox.y1 = pSrcDrawable->y;
			fastExpose = 0;
		}
		if (fastBox.x2 > pSrcDrawable->x + (int) pSrcDrawable->width) {
			fastBox.x2 = pSrcDrawable->x + (int) pSrcDrawable->width;
			fastExpose = 0;
		}
		if (fastBox.y2 > pSrcDrawable->y + (int) pSrcDrawable->height) {
			fastBox.y2 = pSrcDrawable->y + (int) pSrcDrawable->height;
			fastExpose = 0;
		}
	} else {
		REGION_INIT(pGC->pScreen, &rgnDst, &fastBox, 1);
		REGION_INTERSECT(pGC->pScreen, &rgnDst, &rgnDst, prgnSrcClip);
	}


	dstx += pDstDrawable->x;
	dsty += pDstDrawable->y;

	if (pDstDrawable->type == DRAWABLE_WINDOW) {
		if (!((WindowPtr) pDstDrawable)->realized) {
			if (!fastClip)
				REGION_UNINIT(pGC->pScreen, &rgnDst);
			if (freeSrcClip)
				REGION_DESTROY(pGC->pScreen, prgnSrcClip);
			return NULL;
		}
	}
	dx = srcx - dstx;
	dy = srcy - dsty;

	/* Translate and clip the dst to the destination composite clip */
	if (fastClip) {
		RegionPtr       cclip;

		/* Translate the region directly */
		fastBox.x1 -= dx;
		fastBox.x2 -= dx;
		fastBox.y1 -= dy;
		fastBox.y2 -= dy;

		/*
		 * If the destination composite clip is one rectangle we can
		 * do the clip directly.  Otherwise we have to create a full
		 * blown region and call intersect
		 */

		/*
		 * XXX because CopyPlane uses this routine for 8-to-1 bit
		 * copies, this next line *must* also correctly fetch the
		 * composite clip from an mfb gc
		 */

		cclip = cfbGetCompositeClip(pGC);
		if (REGION_NUM_RECTS(cclip) == 1) {
			BoxPtr          pBox = REGION_RECTS(cclip);

			if (fastBox.x1 < pBox->x1)
				fastBox.x1 = pBox->x1;
			if (fastBox.x2 > pBox->x2)
				fastBox.x2 = pBox->x2;
			if (fastBox.y1 < pBox->y1)
				fastBox.y1 = pBox->y1;
			if (fastBox.y2 > pBox->y2)
				fastBox.y2 = pBox->y2;

			/* Check to see if the region is empty */
			if (fastBox.x1 >= fastBox.x2 || fastBox.y1 >= fastBox.y2) {
				REGION_INIT(pGC->pScreen, &rgnDst, NullBox, 0);
			} else {
				REGION_INIT(pGC->pScreen, &rgnDst, &fastBox, 1);
			}
		} else {
			/*
			 * We must turn off fastClip now, since we must
			 * create a full blown region.  It is intersected
			 * with the composite clip below.
			 */
			fastClip = 0;
			REGION_INIT(pGC->pScreen, &rgnDst, &fastBox, 1);
		}
	} else {
		REGION_TRANSLATE(pGC->pScreen, &rgnDst, -dx, -dy);
	}
	if (!fastClip) {
		REGION_INTERSECT(pGC->pScreen, &rgnDst,
				 &rgnDst,
				 cfbGetCompositeClip(pGC));
	}


	/* Do bit blitting */
	numRects = REGION_NUM_RECTS(&rgnDst);

	ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);
	if (numRects && width && height) {
		if (!(pptSrc = (DDXPointPtr) ALLOCATE_LOCAL(numRects *
						    sizeof(DDXPointRec)))) {
			REGION_UNINIT(pGC->pScreen, &rgnDst);
			if (freeSrcClip)
				REGION_DESTROY(pGC->pScreen, prgnSrcClip);
			return NULL;
		}
		pbox = REGION_RECTS(&rgnDst);
		ppt = pptSrc;
		for (i = numRects; --i >= 0; pbox++, ppt++) {
			ppt->x = pbox->x1 + dx;
			ppt->y = pbox->y1 + dy;

			ggiCopyBox(MASTER_VISUAL_VIS(scr),
					ppt->x, ppt->y, width, height,
					pbox->x1, pbox->y1);
		}
		ggiFlush(MASTER_VISUAL_VIS(scr));
		DEALLOCATE_LOCAL(pptSrc);
	}

	if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
			 GGI_ACTYPE_WRITE | GGI_ACTYPE_READ) != 0)
	{
		FatalError("Unable to re-acquire DirectBuffer\n");
	}	/* if */


	prgnExposed = NULL;
	if (pGC->fExpose) {
		/*
		 * Pixmap sources generate a NoExposed (we return NULL to do
		 * this)
		 */
		if (!fastExpose)
			prgnExposed =
				miHandleExposures(pSrcDrawable, pDstDrawable, pGC,
						  origSource.x, origSource.y,
						  (int) origSource.width,
						  (int) origSource.height,
					  origDest.x, origDest.y, GXcopy);
	}
	REGION_UNINIT(pGC->pScreen, &rgnDst);
	if (freeSrcClip)
		REGION_DESTROY(pGC->pScreen, prgnSrcClip);

	return prgnExposed;
}	/* xggiCopyArea */
#endif




Bool xggiAccelSetupGC(int scr, GCPtr pGC)
{
	if (xggiInfo.XGGIGeneration != 0) {
#if XGGI_DEBUG
		fprintf(stderr, "xggiAccelSetupGC already inited\n");
#endif
		return TRUE;
	}	/* if */
	if (SCREEN_GCIDX(scr) < 0) {
#if XGGI_DEBUG
		fprintf(stderr, "xggiAccelSetupGC not ready\n");
#endif
		return TRUE;
	}	/* if */
	/*
	 * Allocate memory for the sw functions
	 */
	GCBACKUP_FUNCS(scr, pGC) = xalloc(sizeof(*pGC->funcs));
	if (!GCBACKUP_FUNCS(scr, pGC))
		goto err0;
	GCBACKUP_OPS(scr, pGC) = xalloc(sizeof(*pGC->ops));
	if (!GCBACKUP_OPS(scr, pGC))
		goto err1;

	/*
	 * Copy the sw functions to their new place :)
	 */
	memcpy(GCBACKUP_FUNCS(scr, pGC), pGC->funcs, sizeof(*pGC->funcs));
	memcpy(GCBACKUP_OPS(scr, pGC), pGC->ops, sizeof(*pGC->ops));

	/* now overload our own functions */
	pGC->ops->PutImage = xggiPutImage;

#if 0	/* Disable xggiCopyArea, until it works correctly */
	pGC->ops->CopyArea = xggiCopyArea;
#endif

	/* This is wrong. pGC initialization must happen per pGC/pScreen */
	xggiInfo.XGGIGeneration = 1;

	return TRUE;

err1:
err0:
	return FALSE;
}	/* xggiAccelSetupGC */
