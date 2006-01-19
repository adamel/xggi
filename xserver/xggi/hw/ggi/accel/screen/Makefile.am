INCLUDES = @XORG_INCS@ -I$(srcdir)/../../include

AM_CFLAGS = @XORG_CFLAGS@ @SERVER_DEFINES@

noinst_LTLIBRARIES = libscreen_drv.la

libscreen_drv_la_SOURCES =	\
	bs_area.c	\
	closescreen.c	\
	copywindow.c	\
	getimage.c	\
	getspans.c	\
	paintwindow.c

SUBDIRS =

EXTRA_DIST = screen.h

