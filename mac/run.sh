#!/bin/bash
# Energy scan for neutrons and gammas: for each particle and energy, fills
# run.template.mac into run.mac, runs ./sim and merges the output with hadd
# into ../outputs/Det_Eff/<particle>/.
# Legacy: it expects output0_t*.root, but the simulation now writes
# output_<N>_<generator>_<date>.root (one merged file in MT mode).

# range START END STEP: prints START, START+STEP, ... up to END.
range(){
     for x in $(seq "$1" "$3" "$2"); do
          echo "$x"
     done
}

NUMOFTHREADS=15
ENERGIES=$(range 1 500 10)
ENERGIES+=$(range 600 5000 100)
PARTICLES=("neutron" "gamma")
NUMOFEVENTS=1000
#MATERIALS=("HDPE" "Pb" "BP")
#THICKNESSES=(2 5 10 15 20)
#ORDERING=("HHBBLLHH" "HHBLHBLH")
#ORDER="HHBLHBLH"
#ORDER="HHBBLLHH"


for PARTICLE in "${PARTICLES[@]}"; do
    for ENERGY in $ENERGIES; do
        sed -e "s|NUMOFTHREADS|$NUMOFTHREADS|g" \
            -e "s|ENERGY|$ENERGY|g" \
            -e "s|PARTICLE|$PARTICLE|g" \
            -e "s|NUMOFEVENTS|$NUMOFEVENTS|g" \
            run.template.mac > run.mac
		./sim run.mac
        DIR="../outputs/Det_Eff/${PARTICLE}"           
        mkdir -p "$DIR"
    	hadd "${DIR}"/output_"${PARTICLE}"_"${ENERGY}"keV_${NUMOFEVENTS}evt.root output0_t*.root
    	rm output0_t*
    done
done
