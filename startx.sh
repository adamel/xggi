#!/bin/sh
#

DIS=$1
if test -z "${DIS}"; then
	DIS=":0"
fi


# Use default wm
if test -z "${WM}"; then
	WM="./app/twm/src/twm"
fi

XMODMAP="./app/xmodmap/xmodmap"

XAUTH="./app/xauth/xauth"


# set up default Xauth info for this machine
case `uname` in
Linux*) 
	if [ -z "`hostname --version 2>&1 | grep GNU`" ]; then
		hostname=`hostname -f`
	else
		hostname=`hostname`
	fi
	;;
*)
	hostname=`hostname`
	;;
esac

authdisplay=${DIS}
mcookie=`dd if=/dev/urandom bs=16 count=1 2>/dev/null | hexdump -e \\"%08x\\"`
for displayname in $authdisplay $hostname$authdisplay; do
	if ! ${XAUTH} list "$displayname" | grep "$displayname " >/dev/null 2>&1; 
	then
		${XAUTH} add $displayname . $mcookie
		removelist="$displayname $removelist"
	fi
done




# We start the clients _first_ with a short delay,
# then the Server. This tricky thing lets the
# Server attached onto the controlling tty and
# therefore needs no root permission.

( # FIXME: export is bash specific!
 DISPLAY=${DIS}; export DISPLAY; \
 sleep 3; ${WM} & sleep 1 ;\
 ${XMODMAP} ./keymaps/xggimap.base ; \
 ${XMODMAP} ./keymaps/xggimap.de_de \
) &

if test -z "${DEBUG}"; then
	exec ./xserver/xggi/hw/ggi/XGGI $@
else
	${DEBUG} ./xserver/xggi/hw/ggi/XGGI
fi
