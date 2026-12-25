#!/bin/sh -e

sym='x'
while [ -n "$sym" ]; do
    make || true
    read -p "Sym? " sym
    if [ -n "$sym" ]; then
	if echo $sym | cut -c 1,1 | grep -q '[a-z]'; then
	    prefix="tw_p"
	else
	    prefix="TW_P"
	fi
	prefixed_sym=${prefix}${sym#*_}
	read -p "Replace with? [$prefixed_sym] " new_sym
	if [ -n "$new_sym" ]; then
	    prefixed_sym=$new_sym
	    echo "$sym -> $new_sym" >> prefix-migration.txt
	fi
	sed -i '' -E "s|\<$sym\>|$prefixed_sym|g" *.c *.h */*.c */*.h
	# sed       -E "s|\<$sym\>|$prefixed_sym|g" */*.c */*.h | grep $sym
	echo "Finished $sym -> $prefixed_sym"
    fi
done
