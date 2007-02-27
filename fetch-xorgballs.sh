#!/bin/sh

WGET=`which wget`
DOWNLOAD_SITE="ftp://ftp.x.org"
DOWNLOAD_URL="${DOWNLOAD_SITE}/pub/X11R7.0/src"

MODULES="app data doc font lib proto util"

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

	cd "${CWD}"
done

exit 0
