INCLUDES = @XORG_INCS@ -I$(srcdir)/../include

AM_CFLAGS = @XORG_CFLAGS@ @SERVER_DEFINES@

noinst_LTLIBRARIES = libaccel_drv.la

libaccel_drv_la_SOURCES = init.c done.c

libaccel_drv_la_LIBADD =	\
	gc/libgc_drv.la		\
	screen/libscreen_drv.la



SUBDIRS = gc screen
