#!/bin/sh

## aggregate throughput tests, lab2b_1.png

# mutex synchronized list operations 
./lab2_list --sync=m --iterations=1000 --threads=16
./lab2_list --sync=m --iterations=1000 --threads=24

# spin-lock synchronized list operations, also used for lab2b_2.png
./lab2_list --sync=s --iterations=1000 --threads=16
./lab2_list --sync=s --iterations=1000 --threads=24

sleep 5
# lab2b_3.png

threads=1
iterations=1
while [ $threads -ne 32 ]; 
do
    while [ $iterations -ne 32 ]; 
    do
        ./lab2_list --threads="$threads" --iterations="$iterations" --yield=id --lists=4
        let iterations*=2
    done
    let iterations=1
    if [ $threads -lt 2 ]; then
        let threads=4
    elif [ $threads -ge 16 ]; then
        let threads*=2
    else
        let threads+=4
    fi
done

let threads=1
let iterations=10
while [ $threads -ne 32 ]; 
do
    while [ $iterations -ne 160 ]; 
    do
        ./lab2_list --threads="$threads" --iterations="$iterations" --sync=s --yield=id --lists=4
        ./lab2_list --threads="$threads" --iterations="$iterations" --sync=m --yield=id --lists=4
        let iterations*=2
    done
    let iterations=10
    if [ $threads -lt 2 ]; then
        let threads=4
    elif [ $threads -ge 16 ]; then
        let threads*=2
    else
        let threads+=4
    fi
done


# lab2b_4.png and 5
lists=1
let threads=1
while [ $threads -ne 16 ]; 
do
    while [ $lists -ne 32 ]; 
    do
        ./lab2_list --threads="$threads" --iterations=1000 --sync=s --lists="$lists"
        ./lab2_list --threads="$threads" --iterations=1000 --sync=m --lists="$lists"
        if [ $lists -le 2 ]; then
            let lists=4
        else
            let lists*=2
        fi
    done
    let lists=1
    if [ $threads -le 4 ]; then
        let threads*=2
    else
        let threads+=4
    fi
done