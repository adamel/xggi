/* $Id: init.c,v 1.1 2003/11/01 23:45:08 cegger Exp $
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

#include "scrnintstr.h"
#include "gcstruct.h"

#include "xggi.h"
#include "xggi_misc.h"
#include "xggi_struct.h"

#include "gc/gc.h"
#include "screen/screen.h"



Bool xggiAccelDestroyGC(int scr, GCPtr pGC)
{
	if (SCREEN_GCINIT(scr) > 1) {
		SCREEN_GCINIT(scr)--;

		/* We can't return TRUE here, because we would
		 * call ourself again in xggiDestroyGC().
		 */
		return FALSE;
	}	/* if */
	if (SCREEN_GCIDX(scr) < 0) {
#ifdef XGGI_DEBUG
		fprintf(stderr, "xggiAccelDestroyGC: Current idx: %i, create an idx for GC first\n",
			SCREEN_GCIDX(scr));
#endif
		return FALSE;
	}	/* if */

	fprintf(stderr, "DestroyGC: GCIdx: %i, gcinit: %i\n",
		SCREEN_GCIDX(scr), SCREEN_GCINIT(scr));

	/*
	 * Copy the sw functions back to their old places
	 */
	memcpy(pGC->funcs, GCBACKUP_FUNCS(scr, pGC), sizeof(*pGC->funcs));
	memcpy(pGC->ops, GCBACKUP_OPS(scr, pGC), sizeof(*pGC->ops));

	/* Free memory */
	xfree(GCBACKUP_FUNCS(scr, pGC));
	xfree(GCBACKUP_OPS(scr, pGC));
	GCBACKUP_FUNCS(scr, pGC) = NULL;
	GCBACKUP_OPS(scr, pGC) = NULL;

	SCREEN_GCINIT(scr) = 0;

	return TRUE;
}	/* xggiAccelDestroyGC */

