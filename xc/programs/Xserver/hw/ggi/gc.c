/* $Id: gc.c,v 1.1 2003/09/07 21:58:33 cegger Exp $
***************************************************************************

   X server for LibGGI - GC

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


Bool xggiCreateGC(GCPtr pGC)
{
	Bool ret = TRUE;
	int scr;

	scr = xggiGetScreenIdx(pGC->pScreen);

	/* first setup the sw rendering stuff */
	switch (SCREEN_ROOTDEPTH(scr)) {
	case 1:
		ret = mfbCreateGC(pGC);
		break;
	case 8:
		ret = cfbCreateGC(pGC);
		break;
	case 15:
	case 16:
		ret = cfb16CreateGC(pGC);
		break;
	case 24:
	case 32:
		if (MASTER_VISUAL(scr).bitsPerPixel == 24) {
			ret = cfb24CreateGC(pGC);
		} else {
			ret = cfb32CreateGC(pGC);
		}
		break;
	}	/* switch */

	/* handle failure */
	if (ret != TRUE) return ret;


	/* then overload the functions again
	 * - this time with our own accelerated
	 * ones
	 */

	return xggiAccelSetupGC(scr, pGC);
}
