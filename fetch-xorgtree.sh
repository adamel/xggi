#!/bin/sh

XORG_CVSROOT=":pserver:anoncvs@anoncvs.freedesktop.org:/cvs/xorg"
XORG_MODULES="app data doc font lib proto util/macros"

XORG_BRANCH=
CVS_OPTS="-z6 -q"

if test ! -d "xserver/"; then
	echo "$0 is intended to run in the xggi source-tree only"
	exit 1
fi


while test $# != 0
do
	case $1 in
	-b)
		shift
		XORG_BRANCH=$1
		;;
	esac

	shift
done


for module in ${XORG_MODULES}
do
	if test -d ${module}; then
		echo "Updating ${module}"
		( cd ${module} && cvs ${CVS_OPTS} update ${XORG_BRANCH} -Pd; )
	else
		echo "Checking out ${module}"
		cvs ${CVS_OPTS} -d${XORG_CVSROOT} checkout ${XORG_BRANCH} -P ${module}
	fi
done

echo "Done. Now run build.sh  to build XGGI"
