INCLUDES = @XORG_INCS@ -I../include

AM_CFLAGS = @XORG_CFLAGS@ @SERVER_DEFINES@

noinst_LTLIBRARIES = libaccel_drv.la

libaccel_drv_la_SOURCES =	\
	init.c		\
	done.c		\
	libgc_drv.la	\
	libscreen_drv.la


SUBDIRS = gc screen
