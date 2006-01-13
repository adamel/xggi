/* $Id: gc.h,v 1.2 2006/01/08 13:32:50 cegger Exp $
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

#ifndef _XGGI_ACCEL_GC_H
#define _XGGI_ACCEL_GC_H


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


RegionPtr xggiCopyArea(
	     DrawablePtr pSrcDrawable,
	     DrawablePtr pDstDrawable,
	     GCPtr pGC,
	     int srcx, int srcy,
	     int width, int height,
	     int dstx, int dsty);

/* implements pScreen->CreateGC */
Bool xggiCreateGC(GCPtr pGC);

void xggiPutImage(DrawablePtr pDrawable,
		     GCPtr pGC, int depth,
		     int x, int y,
		     int w, int h,
		     int leftPad, int format,
		     char *pBits);


#endif	/* _XGGI_ACCEL_GC_H */
