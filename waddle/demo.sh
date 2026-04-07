#!/bin/sh

#set -e

bins="sh ls cat gcc"
dir=/tmp/waddle-demo

bins="`which $bins`"
libs="`libtree -pv $bins | grep runpath | rev | cut -d ' ' -f 2 | rev | sort | uniq`"

make waddle || exit

rm -rf $dir

mkdir -p $dir/bin $dir/lib

cp $bins $dir/bin
cp $libs $dir/lib

find $dir -type f -exec chmod +w {} \;

patchelf --set-rpath /lib $dir/lib/*
patchelf --set-rpath /lib --set-interpreter /lib/ld-linux-x86-64.so.2 $dir/bin/*

#find $dir -type f -exec chmod 0500 {} \;

cp `patchelf --print-interpreter $bins | head -n1` $dir/lib

find $dir -type f

exec env -i PATH=/bin ./waddle \
	--mount-proc \
	--bind-ro /bin $dir/bin \
	--bind-ro /lib $dir/lib \
	-- /bin/sh
