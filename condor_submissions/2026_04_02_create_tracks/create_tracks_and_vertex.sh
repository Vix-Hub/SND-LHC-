#!/bin/bash

# source /eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue/create_tracks_and_vertex.sh 0 1 "."

export EOSSHIP=root://eospublic.cern.ch/

EVENT=$2 # there are 100 simulation files 

N=100   # how many files
BRICK_ID=21
BRICK_TAG=$(printf "b%06d" $BRICK_ID)   # b000021
BRICK_SET="${BRICK_ID}.0.0.0"            # 21.0.0.0
HELPER="0.0"

echo "Set up SND environment"
SNDBUILD_DIR=/afs/cern.ch/work/v/viboccia/public/2026/sw
WORK_DIR=/eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue
TARGET_DIR=/eos/experiment/sndlhc/users/viboccia/Vertexing_Tests/MC_True/numu_inb21/b000021
source /cvmfs/sndlhc.cern.ch/SNDLHC-2023/Aug30/setUp.sh
eval `alienv load -w $SNDBUILD_DIR --no-refresh sndsw/latest`
#eval `alienv enter $SNDBUILD_DIR sndsw/latest-ConvertEmuBaseTracks-release --no-refresh`
echo "Loading FEDRA"
source /afs/cern.ch/work/v/viboccia/public/2026/fedra/setup_new.sh

MAIN_DIR=$PWD
cd $MAIN_DIR
MY_DIR=$EVENT

BRICK_TAG="b000021"
mkdir -p ./$MY_DIR/$BRICK_TAG
cd $MY_DIR/$BRICK_TAG

root -l -q "$WORK_DIR/EmutoTracks2.C($EVENT)"

for X in $(seq 1 "$N"); do
    SRC="${BRICK_TAG}.${HELPER}.$((X + EVENT*100)).trk.root"
    DST="${BRICK_TAG}.${HELPER}.0.trk.root"

    echo "Copying $SRC -> $DST"
    cp "$SRC" "$DST"

    cp "${TARGET_DIR}/${BRICK_TAG}.${HELPER}.0.set.root" "."
    cp "${TARGET_DIR}/vertex.rootrc" "."
    emvertex -set=$BRICK_SET -v=3

    python /afs/cern.ch/work/v/viboccia/public/condor_submissions/SND@LHC/Vertexing_Tests_MC/2026_02_04_create_tracks/compare_vertices_new.py 21 $X

    mv "$SRC" "${TARGET_DIR}/${BRICK_TAG}.${HELPER}.$((X + EVENT*100)).trk.root"
    mv $BRICK_TAG.0.0.0.vtx.root "${TARGET_DIR}/${BRICK_TAG}.0.0.$((X + EVENT*100)).vtx.root"
    mv $BRICK_TAG.0.0.$X.vtx_comp.root "${TARGET_DIR}/$BRICK_TAG.0.0.$((X + EVENT*100)).vtx_comp.root"
done