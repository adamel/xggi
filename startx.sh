#!/bin/sh
#

DIS=$1
if test -z "${DIS}"; then
	DIS=":0"
fi


# Use default wm
if test -z "${WM}"; then
	WM="./xc/programs/twm/twm"
fi

XMODMAP="./xc/programs/xmodmap/xmodmap"

# We start the clients _first_ with a short delay,
# then the Server. This tricky thing lets the
# Server attached onto the controlling tty and
# therefore needs no root permission.

( # FIXME: export is bash specific!
 export DISPLAY=$DIS ; sleep 3; ${WM} & sleep 1 ;\
 ${XMODMAP} ./keymaps/xggimap.base ; \
 ${XMODMAP} ./keymaps/xggimap.de_de \
) &

exec ./xc/programs/Xserver/XGGI $* -noxfreeemu
