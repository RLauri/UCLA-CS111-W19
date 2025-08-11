#!/bin/sh

threads=2
iterations=1
IFS=""
StringArray=( "--yield=i" 
	"--yield=d" 
	"--yield=l"
	"--yield=il"
    "--yield=dl"
    "--yield=id"
    "--yield=idl" )

while [ $iterations -ne 30000 ];
do
	./lab2_list --iterations="$iterations" 
	if [ $iterations -le 1000 ]; then
		let iterations*=10
	else	
		let iterations+=10000
	fi
done

let iterations=1
while [ $threads -ne 16 ]; 
do
	echo 1
    while [ $iterations -ne 10000 ]; 
    do
        ./lab2_list --threads="$threads" --iterations="$iterations" 
        let iterations*=10
    done	
	if [ $threads -le 4 ]; then 
		let threads*=2
	else
		let threads+=4
	fi
    let iterations=1
done


let threads=2
for ((i = 0; i < 7; i++));
do
	while [ $threads -ne 16 ]; 
	do
		while [ $iterations -ne 64 ]; 
		do
			./lab2_list --threads="$threads" --iterations="$iterations" "${StringArray[$i]}"
			let iterations*=2
		done	
		if [ $threads -le 4 ]; then 
			let threads*=2
		else
			let threads+=4
		fi
		let iterations=1
	done
	let threads=2
done


for ((i = 0; i < 7; i++));
do
	while [ $threads -ne 16 ]; 
	do
		while [ $iterations -ne 64 ]; 
		do
			./lab2_list --sync=s --threads="$threads" --iterations="$iterations" "${StringArray[$i]}"
			let iterations*=2
		done	
		if [ $threads -le 4 ]; then 
			let threads*=2
		else
			let threads+=4
		fi
		let iterations=1
	done
	let threads=2
done

for ((i = 0; i < 7; i++));
do
	while [ $threads -ne 16 ]; 
	do
		while [ $iterations -ne 64 ]; 
		do
			./lab2_list --sync=m --threads="$threads" --iterations="$iterations" "${StringArray[$i]}"
			let iterations*=2
		done	
		if [ $threads -le 4 ]; then 
			let threads*=2
		else
			let threads+=4
		fi
		let iterations=1
	done
	let threads=2
done

let threads=1
while [ $threads -ne 28 ]; 
do
    ./lab2_list --sync=m --threads="$threads" --iterations=1000 
    if [ $threads -le 4 ]; then 
		let threads*=2
	else
		let threads+=4
	fi
done	
let threads=1
while [ $threads -ne 28 ]; 
do
    ./lab2_list --sync=s --threads=24 --iterations=1000 
    if [ $threads -le 4 ]; then 
		let threads*=2
	else
		let threads+=4
	fi
done

exit 0