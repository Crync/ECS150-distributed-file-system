#!/bin/bash
for a in {0..15}; do
    ./ds3touch d.img 0 fff${a}.txt
done