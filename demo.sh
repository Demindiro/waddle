#!/bin/sh

#set -e

bins="sh ls cat gcc mkdir rmdir id ping env ip curl df"
dir=/tmp/waddle-demo
overlay=/tmp/waddle-demo-overlay
overlay_work=/tmp/waddle-demo-overlay-work

bins="`which $bins`"
libs="`libtree -pv $bins | grep runpath | rev | cut -d ' ' -f 2 | rev | sort | uniq`"

./build.sh || exit

rm -rf $dir $overlay $overlay_work

mkdir -p $dir/bin $dir/lib $dir/etc

mkdir -p $overlay $overlay_work # TODO

cp $bins $dir/bin
cp $libs $dir/lib

find $dir -type f -exec chmod +w {} \;

patchelf --set-rpath /lib $dir/lib/*
patchelf --set-rpath /lib --set-interpreter /lib/ld-linux-x86-64.so.2 $dir/bin/*

#find $dir -type f -exec chmod 0500 {} \;

cp `patchelf --print-interpreter $bins | head -n1` $dir/lib

find $dir -type f

cp /etc/protocols $dir/etc/protocols

exec env -i PATH=/bin ./bin/waddle \
	--net \
	--mount-proc \
	--base $dir \
	--overlay $overlay $overlay_work \
	--bind /dev /dev \
	--uid 1234 \
	--gid 5678 \
	-- /bin/sh
