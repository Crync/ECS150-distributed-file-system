#!/bin/bash
for a in {91..171}; do
    ./ds3rm d.img 0 file${a}.txt
done