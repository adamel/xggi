/* $Id: accel_gc.c,v 1.2 2003/10/26 23:12:47 cegger Exp $
***************************************************************************

   X server for LibGGI - helper functions

   Copyright (C) 1997	   Jason McMullan	[jmcc@cs.cmu.edu]
   Copyright (C) 1997	   Michael Krause	[rawstyle@ms.demo.org]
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
			char * pBits)
{
	int scr;

	scr = xggiGetScreenIdx(pGC->pScreen);

	if ((pGC->alu == GXcopy) && (format == ZPixmap)) {
		ggiResourceRelease(MASTER_VISUAL(scr).dbuf->resource);

		ggiPutBox(MASTER_VISUAL_VIS(scr),
			x + pDrawable->x, y + pDrawable->y,
			w, h, (void *)(pBits));
		ggiFlush(MASTER_VISUAL_VIS(scr));
		if (ggiResourceAcquire(MASTER_VISUAL(scr).dbuf->resource,
					GGI_ACTYPE_WRITE | GGI_ACTYPE_READ) != 0)
		{
			FatalError("Unable to re-acquire DirectBuffer\n");
		}	/* if */
		return;
	}	/* if */

	GCBACKUP_OPS(scr, pGC)->PutImage(pDrawable,
			pGC, depth, x,y, w,h,
			leftPad, format, pBits);

	return;
}	/* xggiPutImage */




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

#if XGGI_DEBUG
	fprintf(stderr, "xggiAccelSetupGC init\n");

	fprintf(stderr, "xggiAccelSetupGC: pGC = %p, ops = %p, putimage = %p\n",
		pGC, pGC->ops, pGC->ops->PutImage);
	fprintf(stderr, "xggiAccelSetupGC: pGC (Backup) = %p\n",
		GCBACKUP_OPS(scr, pGC));
#endif

#if 0
	GCBACKUP_OPS(scr, pGC)->PutImage = pGC->ops->PutImage;
	pGC->ops->PutImage = xggiPutImage;
#endif

	xggiInfo.XGGIGeneration = 1;

	return TRUE;
}	/* xggiAccelSetupGC */
