#!/bin/bash

for k in {5..100..5}; do
  ./ns3 run "scratch/throput --tcpVariant=ns3::TcpDctcp --K=$k"
done
