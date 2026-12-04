#!/bin/bash
 
# Request resources:
#SBATCH -N 1
#SBATCH -c 128
#SBATCH --mem=200G
#SBATCH --time=0-06:00:00
#SBATCH --gres=tmp:1G
#SBATCH -p multi
#SBATCH -o runs/out_witmax-%j.log
#SBATCH -e runs/err_witmax-%j.log
 
# Commands to be run:
./build_witmax/src/SortNetSAT
