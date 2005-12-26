/* $Id: render.c,v 1.2 2005/12/20 23:52:20 cegger Exp $
***************************************************************************

   X server for LibGGI - RENDER extension

   Copyright (C) 2003	Christoph Egger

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

#ifdef HAVE_XORG_CONFIG_H
#include <xorg-config.h>
#endif


#ifdef RENDER
#include "fb.h"
#include "picturestr.h"
#endif
#include <X11/extensions/render.h>

#include "xggi.h"
#include "xggi_Xext.h"


int xggiXextRenderInit(int scr)
{
	fbPictureInit(SCREEN_SCR(scr), NULL, 0);
#if 0
	PictureSetSubpixelOrder(SCREEN_SCR(scr), SubPixelUnknown);
#else
	PictureSetSubpixelOrder(SCREEN_SCR(scr), SubPixelHorizontalRGB);
#endif
	return 0;
}	/* xggiXextRenderInit */
