#!/bin/sh
#

DIS=$1
if test -z "${DIS}"; then
	DIS=":0"
fi

# We start the clients _first_ with a short delay,
# then the Server. This tricky thing lets the
# Server attached onto the controlling tty and
# therefore needs no root permission.

(export DISPLAY=$DIS ; sleep 3; wmaker & sleep 1 ;\
 xmodmap ./keymaps/xggimap.base ; \
 xmodmap ./keymaps/xggimap.de_de \
) &

exec ./xc/programs/Xserver/XGGI $* -noxfreeemu
