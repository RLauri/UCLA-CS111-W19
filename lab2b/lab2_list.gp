#! /usr/bin/gnuplot
#
# purpose:
#	 generate data reduction graphs for the multi-threaded list project
#
# input: lab2_list.csv
#	1. test name
#	2. # threads
#	3. # iterations per thread
#	4. # lists
#	5. # operations performed (threads x iterations x (ins + lookup + delete))
#	6. run time (ns)
#	7. run time per operation (ns)
#   8. 
#
# output:
#	lab2_list-1.png ... cost per operation vs threads and iterations
#	lab2_list-2.png ... threads and iterations that run (un-protected) w/o failure
#	lab2_list-3.png ... threads and iterations that run (protected) w/o failure
#	lab2_list-4.png ... cost per operation vs number of threads
#
# Note:
#	Managing data is simplified by keeping all of the results in a single
#	file.  But this means that the individual graphing commands have to
#	grep to select only the data they want.
#
#	Early in your implementation, you will not have data for all of the
#	tests, and the later sections may generate errors for missing data.
#

# general plot parameters
set terminal png
set datafile separator ","

# how many threads/iterations we can run without failure (w/o yielding)
set title "List2b_1: Aggregate Throughput of Synchronization Mechanisms vs Threads"
set xlabel "# of Threads"
set logscale x 2
set ylabel "Aggregate Throughput (total operations/sec)"
set logscale y 10
set output 'lab2b_1.png'

# grep out only single threaded, un-protected, non-yield results
plot \
     "< grep -E '^list-none-m,[0-9]*,1000,1,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title 'Mutex Synchronization' with linespoints lc rgb 'red', \
     "< grep -E '^list-none-s,[0-9]*,1000,1,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title 'Spin-Lock Synchronization' with linespoints lc rgb 'green'

set title "List2b_2: Average Operation/Total Wait-for-lock Times vs Threads for Mutexes"
set xlabel "# of Threads"
set logscale x 2
set xrange [0.75:]
set ylabel "Average Operation/Wait-for-lock Times"
set logscale y 10
set output 'lab2b_2.png'
set key left top

plot \
     "< grep -E '^list-none-m,[0-9]*,1000,1,' lab2b_list.csv" using ($2):($7) \
	title 'Average Operation Time (ns)' with linespoints lc rgb 'red', \
     "< grep -E '^list-none-m,[0-9]*,1000,1,' lab2b_list.csv" using ($2):($8) \
	title 'Average Wait-for-lock Time (ns)' with linespoints lc rgb 'green'
     

# note that unsuccessful runs should produce no output

set title "List2b_3: Iterations that Run Without Failure, 4 Lists and ID Yielding"
set logscale x 2
set xrange [0.75:]
set xlabel "# of Threads"
set ylabel "Successful Iterations"
set logscale y 10
set output 'lab2b_3.png'
set key left top
plot \
    "< grep -E '^list-id-none,[0-9]+,[0-9]+,4,' lab2b_list.csv" using ($2):($3) \
	with points lc rgb "red" title "No Sync", \
    "< grep -E '^list-id-s,[0-9]+,[0-9]+,4,' lab2b_list.csv" using ($2):($3) \
	with points lc rgb "green" title "Spin-lock Sync", \
    "< grep -E '^list-id-m,[0-9]+,[0-9]+,4,' lab2b_list.csv" using ($2):($3) \
	with points lc rgb "blue" title "Mutex Sync"
    
#
# "no valid points" is possible if even a single iteration can't run
#

# unset the kinky x axis
# unset xtics
# set xtics

set title "List2b_4: Aggregate Throughput of Mutex Synchronization vs Threads for Various # of Lists"
set xlabel "# of Threads"
set logscale x 2
unset xrange
set xrange [0.75:]
set ylabel "Aggregate Throughput (total operations/sec)"
set logscale y 10
set output 'lab2b_4.png'
set key right top

plot \
     "< grep -E '^list-none-m,[0-9]{1}[2]?,1000,1,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '1 list' with linespoints lc rgb 'blue', \
     "< grep -E '^list-none-m,[0-9]{1}[2]?,1000,4,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '4 lists' with linespoints lc rgb 'green', \
     "< grep -E '^list-none-m,[0-9]{1}[2]?,1000,8,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '8 lists' with linespoints lc rgb 'red', \
     "< grep -E '^list-none-m,[0-9]{1}[2]?,1000,16,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '16 lists' with linespoints lc rgb 'violet'

set title "List2b_5: Aggregate Throughput of Spin-lock Synchronization vs Threads for Various # of Lists"
set xlabel "# of Threads"
set logscale x 2
unset xrange
set xrange [0.75:]
set ylabel "Aggregate Throughput (total operations/sec)"
set logscale y 10
set output 'lab2b_5.png'
set key right top
plot \
     "< grep -E '^list-none-s,[0-9]{1}[2]?,1000,1,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '1 list' with linespoints lc rgb 'blue', \
     "< grep -E '^list-none-s,[0-9]{1}[2]?,1000,4,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '4 lists' with linespoints lc rgb 'green', \
     "< grep -E '^list-none-s,[0-9]{1}[2]?,1000,8,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '8 lists' with linespoints lc rgb 'red', \
     "< grep -E '^list-none-s,[0-9]{1}[2]?,1000,16,' lab2b_list.csv" using ($2):(1000000000/($7)) \
	title '16 lists' with linespoints lc rgb 'violet'