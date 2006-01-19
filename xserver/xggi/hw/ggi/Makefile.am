SUBDIRS = accel include input Xext

DIST_SUBDIRS = $(SUBDIRS)

bin_PROGRAMS = XGGI

AM_CFLAGS = @XORG_CFLAGS@ @SERVER_DEFINES@
INCLUDES = @XORG_INCS@ -I$(srcdir)/include/

noinst_LTLIBRARIES = libxggi.la

OS_LIBS = -lggi -lgii -lgg

libxggi_la_SOURCES = graphics.c misc.c mode.c screen.c visual.c	\
	$(top_srcdir)/Xi/stubs.c	\
	$(top_srcdir)/Xext/dpmsstubs.c	\
	$(top_srcdir)/mi/miinitext.c	\
	$(top_srcdir)/fb/fbcmap.c

libxggi_la_LIBADD =	\
	accel/libaccel_drv.la	\
	input/libinput_drv.la	\
	Xext/libxext_drv.la	\
	@XORG_LIBS@		\
	@XORG_CORE_LIBS@	\
	@XSERVER_LIBS@		\
	$(OS_LIBS)

XGGI_SOURCES =

DISTCLEANFILES =

XGGI_LDADD = libxggi.la


if SOLARIS_ASM_INLINE
# Needs to be built before any files are compiled when using Sun compilers
# so in*/out* inline definitions are properly processed.

BUILT_SOURCES = os-support/solaris/solaris-$(SOLARIS_INOUT_ARCH).il

os-support/solaris/solaris-$(SOLARIS_INOUT_ARCH).il:
	cd os-support/solaris ; make solaris-$(SOLARIS_INOUT_ARCH).il
endif

# do not use $(mkdir_p) if you want automake 1.7 to work
install-data-local:
	mkdir -p $(DESTDIR)$(logdir)


install-exec-local: install-binPROGRAMS
	(cd $(DESTDIR)$(bindir) && rm -f X && ln -s XGGI X)

EXTRA_DIST =
