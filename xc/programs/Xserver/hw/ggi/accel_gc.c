/* $Id: xggi_misc.h,v 1.1 2003/09/07 21:58:33 cegger Exp $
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

	SCREEN_GC_OPS(scr)->PutImage(pDrawable,
				SCREEN_GC(scr), depth,
				x,y, w,h,
				leftPad, format, pBits);
	return;
}	/* xggiPutImage */




Bool xggiAccelSetupGC(int scr, GCPtr pGC)
{
	SCREEN_GC(scr) = safe_alloc(sizeof(*pGC));
	SCREEN_GC_FUNCS(scr) = safe_alloc(sizeof(pGC->funcs));
	SCREEN_GC_OPS(scr) = safe_alloc(sizeof(pGC->ops));

	memcpy(SCREEN_GC(scr), pGC, sizeof(*pGC));
	memcpy(SCREEN_GC_FUNCS(scr), pGC->funcs, sizeof(pGC->funcs));
	memcpy(SCREEN_GC_OPS(scr), pGC->ops, sizeof(pGC->ops));

#if 0
	SCREEN_GC_OP(scr)->PutImage = pGC->ops->PutImage;
	pGC->ops->PutImage = xggiPutImage;
#endif

	return TRUE;
}	/* xggiAccelSetupGC */
