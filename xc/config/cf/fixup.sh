#!/bin/sh

sed -e 's/XFree86Devel/XGGIDevel/g' $1 > $1.new
mv $1.new $1
