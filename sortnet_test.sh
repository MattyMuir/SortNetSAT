#!/bin/bash
 
# Request resources:
#SBATCH -N 1
#SBATCH -c 128
#SBATCH --mem=200G
#SBATCH --time=00:02:00
#SBATCH --gres=tmp:1G
#SBATCH -p test
#SBATCH -o runs/test-out-%j.log
#SBATCH -e runs/test-err-%j.log
 
# Commands to be run:

#./build/src/SortNetSAT

module load vtune
vtune -collect hotspots -knob sampling-mode=sw -duration 60 -result-dir profiling/run-${SLURM_JOB_ID} -- ./build/src/SortNetSAT