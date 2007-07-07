#!/bin/sh

WGET=`which wget`
DOWNLOAD_SITE="ftp://ftp.x.org"
DOWNLOAD_URL="${DOWNLOAD_SITE}/pub/X11R7.0/src"

MODULES="app data doc font lib proto util"

echo "${WGET}" | grep "^no wget" >/dev/null
if test $? -eq 0; then
	echo "wget not found"
	exit 1
fi

if test -z "${WGET}"; then
	echo "wget not found"
	exit 1
fi

CWD=`pwd`
for MODULE in ${MODULES}
do
	mkdir -p ${MODULE}
	cd ${MODULE}
	${WGET} --retr-symlinks -N "${DOWNLOAD_URL}/${MODULE}/*.tar.bz2"

	if test "${MODULE}" = "lib"; then
		# Replace libXfont-X11R7.0-1.0.0.tar.bz2 with a version
		# which builds with freetype2 2.3.x
		# Hint taken from http://wiki.x.org/wiki/ModularDevelopersGuide
		rm libXfont-X11R7*.tar.*
		${WGET} "http://xorg.freedesktop.org/releases/individual/lib/libXfont-1.2.0.tar.bz2"
	fi

	cd "${CWD}"
done

exit 0
