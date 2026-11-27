#!/bin/bash
F=.
OUT=pak
mkdir $OUT
mkdir $OUT/src
find $F/Src -name "*.c" -or -name "*.h" | while read r;do cp $r pak/src;done
cp $F/Makefile.Vystup $OUT/Makefile
