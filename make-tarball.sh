#!/bin/sh

#
# Note, this script is intended to make release-tarballs.
# It assumes you run build.sh successfully before this.
# Syntax is identical to build.sh

#set -x


# global environment variables you may set:
# CACHE: absolute path to a global autoconf cache
# QUIET: hush the configure script noise
# CONFFLAGS: flags to pass to all configure scripts

failed() {
	exit 1
}

build() {
	echo "Building $1 module component $2..."
	cd $1/$2

	if test "$1" = "xserver" && test "$2" = "xggi"; then
		GGIROOT="--with-ggi=${GGIPREFIX}"
	else
		GGIROOT=
	fi

	# The CVS tree has a autogen.sh script, the release tarball not.
	if test -r "autogen.sh"; then
		AUTOGEN="sh autogen.sh"
	else
		AUTOGEN="sh configure"
	fi

	CONFIGURE_FLAGS="${GGIROOT} ${QUIET:+--quiet} ${CACHE:+--cache-file=}${CACHE} ${CONFFLAGS}"

	# Use "${AUTOGEN}" since some scripts are not executable in CVS
	${AUTOGEN} --prefix=${PREFIX} ${CONFIGURE_FLAGS} || failed autogen $1 $2
	make || failed make $1 $2
	if test x"${CLEAN}" = x1; then
		make clean || failed clean $1 $2
	fi

	make DISTCHECK_CONFIGURE_FLAGS="${CONFIGURE_FLAGS}" distcheck || failed distcheck $1 $2

	cd ../..
}


build_xserver() {
	build xserver xggi
}


create_release() {
	mv ./xserver/xggi/xggi-server-*.tar.bz2 ./xserver/

	FILELIST="./xserver/xggi-server-*.tar.bz2 ./keymaps/xggimap.* ./README.* ./fetch-xorgballs.sh ./build-release.sh ./startx.sh"
	VERSION=`ls -1 ./xserver/xggi-server-*.tar.bz2 | sed -n -e 's;.*xggi-server-\([0-9]\{1,\}\.[0-9]\{1,\}\.[0-9]\{1,\}.*\)\.tar\.bz2.*;\1;p'`

	mkdir -p ./xggi-${VERSION}
	mkdir -p ./xggi-${VERSION}/xserver
	mkdir -p ./xggi-${VERSION}/keymaps

	cp ${FILELIST} ./xggi-${VERSION}
	mv ./xggi-${VERSION}/xggi-server-*.tar.bz2 ./xggi-${VERSION}/xserver/
	mv ./xggi-${VERSION}/xggimap.* ./xggi-${VERSION}/keymaps/

	XGGITAR="xggi-${VERSION}.src.tar"
	tar -c -f ${XGGITAR} ./xggi-${VERSION}
	bzip2 ${XGGITAR}

	tar -c -f ${XGGITAR} ./xggi-${VERSION}
	gzip ${XGGITAR}

	rm -rf ./xggi-${VERSION}
}


usage() {
	echo "Usage: $0 [options] prefix"
	echo "  where options are:"
	echo "  -c : run make clean in addition to others"
	echo "  -s sudo-command : sudo command to use"
	echo "  --with-ggi : path to installed ggi"
}

# Process command line args
while test $# != 0
do
	case $1 in
	-s)
	    shift
	    SUDO=$1
	    ;;
	-c)
	    CLEAN=1
	    ;;
	--with-ggi)
	    shift
	    GGIPREFIX=$1
	    ;;
	--with-ggi=*)
	    GGIPREFIX=`echo $1 | cut -d"=" -f2-`
	    ;;
	-*) echo "Unknown option \"$1\""
	    usage
	    exit
	    ;;
	*)
	    PREFIX=$1
	    ;;
	esac

	shift
done

if test x"${PREFIX}" = x; then
	usage
	exit
fi


ACLOCAL_LOCALDIR="${DESTDIR}${PREFIX}/share/aclocal"

# The following is required to make aclocal to find our .m4 macros
if test x"${ACLOCAL}" = x; then
	ACLOCAL="aclocal -I ${ACLOCAL_LOCALDIR}"
else
	ACLOCAL="${ACLOCAL} -I ${ACLOCAL_LOCALDIR}"
fi
export ACLOCAL


# The following is required to make pkg-config find our .pc metadata files
if test x"${PKG_CONFIG_PATH}" = x; then
	PKG_CONFIG_PATH=${DESTDIR}${PREFIX}/lib/pkgconfig
else
	PKG_CONFIG_PATH=${DESTDIR}${PREFIX}/lib/pkgconfig:${PKG_CONFIG_PATH}
fi
export PKG_CONFIG_PATH


# Set the library path so that locally built libs will be found by apps
if test x"${LD_LIBRARY_PATH}" = x; then
	LD_LIBRARY_PATH=${DESTDIR}${PREFIX}/lib
else
	LD_LIBRARY_PATH=${DESTDIR}${PREFIX}/lib:${LD_LIBRARY_PATH}
fi
export LD_LIBRARY_PATH


# Set the path so that locally built apps will be found and used
if test x"${PATH}" = x; then
	PATH=${DESTDIR}${PREFIX}/bin
else
	PATH=${DESTDIR}${PREFIX}/bin:${PATH}
fi
export PATH


# Set the default font path for xserver/xggi unles it's already set
if test x"${FONTPATH}" = x; then
	FONTPATH="${PREFIX}/lib/X11/fonts/misc/,${PREFIX}/lib/X11/fonts/Type1/,${PREFIX}/lib/X11/fonts/75dpi/,${PREFIX}/lib/X11/fonts/100dpi/,${PREFIX}/lib/X11/fonts/cyrillic/,${PREFIX}/lib/X11/fonts/TTF/"
	export FONTPATH
fi



date

build_xserver

create_release

date
