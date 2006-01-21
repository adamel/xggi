INCLUDES = @XORG_INCS@ -I$(srcdir)/../../include

AM_CFLAGS = @XORG_CFLAGS@ @SERVER_DEFINES@

noinst_LTLIBRARIES = libgc_drv.la

libgc_drv_la_SOURCES =	\
	gcfuncs.c	\
	fillspans.c	\
	setspans.c	\
	putimage.c	\
	copyarea.c	\
	copyplane.c	\
	polypoint.c	\
	polylines.c	\
	polysegment.c	\
	polyrectangle.c	\
	polyarc.c	\
	fillpolygon.c	\
	polyfillrect.c	\
	polyfillarc.c	\
	polytext8.c	\
	polytext16.c	\
	imagetext8.c	\
	imagetext16.c	\
	imageglyphblt.c	\
	polyglyphblt.c	\
	pushpixels.c


SUBDIRS =

EXTRA_DIST = gc.h
