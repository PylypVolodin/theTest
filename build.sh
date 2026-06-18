#!/bin/bash
 	
sudo nft flush ruleset

rm -rf build && mkdir build && cd build

cmake ..
make

./drone_flight