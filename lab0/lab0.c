#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

void sigsegv_handler(int sig)
{
    fprintf(stderr, "segmentation fault encountered with \'--catch\' option chosen; found by signal %d! Exiting program...\n", sig);
    exit(4);
}

void syntax_checker(int argc, char **argv)
{
    static struct option long_options[] = {
        {"input=",    required_argument, NULL, 1},
        {"output=",   required_argument, NULL, 2},
        {"segfault",  no_argument,       NULL, 3},
        {"catch",     no_argument,       NULL, 4},
        {"dump-core", no_argument,       NULL, 5},
        {0,           0,                 0,    0}    
    };
    int curr_ind;
    int opt;
    opterr = 0;
    while (1) 
    {
        curr_ind = optind ? optind : 1;
        
        opt = getopt_long(argc, argv, ":", long_options, NULL);
       
        if (opt == -1) 
            break;
        else if (opt == '?')
        {
            fprintf(stderr, "Invalid option: \'%s\'\n\n"
                "Useage:\n"
                "--input=*filename* (uses the specified file as input)\n"
                "--output=*filename* (creates the file and writes output to it)\n"
                "--segfault (forces a segmentation fault immediately)\n"
                "--catch (sets up a handler to monitor for a caused segfault and produces an error message if one is produced\n"
                "--dump-core (dumps core on segfaults, turns off --catch if it was previously stated)\n", 
                argv[curr_ind]);
            exit(1);
        }    
        else if (opt == ':')
        {
            fprintf(stderr, "Invalid useage: option \'%s\' requires a filename argument to be used in conjunction with\n", 
                argv[curr_ind]);
            exit(1);
        }
        else 
            continue;
    }
}

void option_executer(int argc, char **argv)
{
    static struct option long_options[] = {
        {"input=",    required_argument, NULL, 1},
        {"output=",   required_argument, NULL, 2},
        {"segfault",  no_argument,       NULL, 3},
        {"catch",     no_argument,       NULL, 4},
        {"dump-core", no_argument,       NULL, 5},
        {0,           0,                 0,    0}
    };
    int opt;
    int ifd, ofd;
    
    opterr = 0;
    optind = 1;
    while (1)
    {
        opt = getopt_long(argc, argv, ":", long_options, NULL);

        // no options left
        if (opt == -1)
            break;
        // input
        else if (opt == 1)
        {
            ifd = open(optarg, O_RDONLY);
            if (ifd >= 0)
            {
                close(0);
	        dup(ifd);
	        close(ifd);
            }
            else
            {
                fprintf(stderr, "Error encounter opening input file \'%s\'.\n"
                    "Error code: %s. Exiting now...\n", optarg, strerror(errno));
                exit(2);
            }    
        }
        // output
        else if (opt == 2)
        {
            ofd = creat(optarg, 0666);
            if (ofd >= 0)
            {
	        close(1);
	        dup(ofd);
	        close(ofd);
            } 
            else
            {
                fprintf(stderr, "Error encountered creating output file \'%s\'.\n"
                    "Error code: %s. Exiting now...\n", optarg, strerror(errno));
                exit(3);
            }
        }
        // segfault
        else if (opt == 3)
        {
            char *segmentator = NULL;
            *segmentator = 42;
        }
        // catch
        else if (opt == 4)
        {
            signal(SIGSEGV, sigsegv_handler);
        }
        // dump-core
        else if (opt == 5)
        {
            signal(SIGSEGV, SIG_DFL);
        }
    }
}

void do_rw()
{
    char buf;
    char codeBuf;
    while ((codeBuf = read(0, &buf, 1)) == 1)
    {
        if (write(1, &buf, 1) == 1)
            continue;
        else
        {
            fprintf(stderr, "Error encountered while writing output values.\n"
                "Error code: %s. Exiting now...\n", strerror(errno));
            exit(3);
        }   
    }
    if (codeBuf == 0)
        exit(0);
    else
    {
        fprintf(stderr, "Error encountered while reading in input values.\n"
            "Error code: %s. Exiting now...\n", strerror(errno));
        exit(2);
    }
}
int main(int argc, char **argv)
{
    syntax_checker(argc, argv);
    option_executer(argc, argv);
    do_rw(); 
    exit(0);
}

