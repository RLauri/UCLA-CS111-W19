#!/bin/sh

threads=1
iterations=100
IFS=""
StringArray=( "--sync=m" 
	"--sync=c" 
	""
	"--sync=s" )

for ((i = 0; i < 4; i++));
do
	while [ $threads -ne 32 ]; 
	do
		while [ $iterations -ne 10000000 ]; 
		do
			./lab2_add --threads="$threads" --iterations="$iterations" "${StringArray[$i]}"
			let iterations*=10
		done	
		let threads*=2
		let iterations=100
	done
	let threads=1
done

for ((i = 0; i < 3; i++));
do
	while [ $threads -ne 32 ]; 
	do
		while [ $iterations -ne 10000000 ]; 
		do
			./lab2_add --yield --threads="$threads" --iterations="$iterations" "${StringArray[$i]}"
			let iterations*=10
		done	
		let threads*=2
		let iterations=100
	done
	let threads=1
done

while [ $threads -ne 32 ]; 
do
	while [ $iterations -ne 100000 ]; 
	do
		./lab2_add --threads="$threads" --iterations="$iterations" "--sync=s"
		let iterations*=10
	done	
	let threads*=2
	let iterations=100
done

exit 0
