#!/bin/sh
#

DIS=$1
if test -z "${DIS}"; then
	DIS=":0"
fi

(export DISPLAY=$DIS ; sleep 3; wmaker & sleep 1 ;\
 xmodmap ./keymaps/xggimap.base ; \
 xmodmap ./keymaps/xggimap.de_de \
) &

exec ./xc/programs/Xserver/XGGI $* -noxfreeemu
