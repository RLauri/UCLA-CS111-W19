// NAME:  Ryan Lauri
// EMAIL: ryanlauri@g.ucla.edu
// ID:    105021006

#define _POSIX_C_SOURCE 200809L     // needed for some file flags when developing on my laptop's Arch Linux install from home
#define _DEFAULT_SOURCE

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>

struct PIDInfo {
    char*      out;
    siginfo_t  info;
    int        length;
    int        size;
    id_t      p;
};

int    exitStatus;
int    fDCount;
int    fDArraySize;
int*   fDArray;
int*   sigIgnArray;
int    sigIgnArraySize;
int    sigCount;
struct PIDInfo* PIDArray;
int    PIDArraySize;
int    PIDCount;
bool   flagCheck;
int    fileFlags;
int    PIDStart;

void freeEverything()
{
    for (int i = 0; i < fDCount; i++)
	    close(fDArray[i]);
    free(fDArray);
    free(sigIgnArray);
    for (int i = 0; i != PIDCount; i++)
        free(PIDArray[i].out);
    free(PIDArray);
}

bool resizeSIGArray()
{
    int *temp  = realloc(sigIgnArray, sigIgnArraySize * 2 * sizeof(*sigIgnArray));
	if (temp == NULL)
	{
	    fprintf(stderr, "Error encountered resizing signal list.\n"
		    "Error code: %s.\n", strerror(errno));
        fflush(stderr);
	    exitStatus = 1;
	    return false;
	}
	else
    {
        sigIgnArraySize *= 2;
	    sigIgnArray = temp;
        return true;
    }
}

bool resizePIDArrayOut(int index)
{
    char *temp  = realloc(PIDArray[index].out, PIDArray[index].size * 2 * sizeof(*PIDArray->out));
	if (temp == NULL)
	{
	    fprintf(stderr, "Error encountered resizing process ID list.\n"
		    "Error code: %s.\n", strerror(errno));
        fflush(stderr);
	    exitStatus = 1;
	    return false;
	}
	else
    {
        PIDArray[index].size *= 2;
	    PIDArray[index].out = temp;
        return true;
    }
}

int resizePIDArray()
{
    struct PIDInfo *temp  = realloc(PIDArray, PIDArraySize * 2 * sizeof(*PIDArray));
	if (temp == NULL)
	{
	    fprintf(stderr, "Error encountered resizing process ID list.\n"
		    "Error code: %s.\n", strerror(errno));
        fflush(stderr);
	    exitStatus = 1;
	    return false;
	}
	else
    {
        PIDArraySize *= 2;
	    PIDArray = temp;
        return true;
    }
}

void doCommand(int pos, int optind, int verbose, char ** argv)
{
    int tempI;
    pid_t p;
    
    if (atoi(argv[pos]) >= fDCount ||
        atoi(argv[pos + 1]) >= fDCount ||
        atoi(argv[pos + 2]) >= fDCount)
    {
	    fprintf(stderr, "Error encountered: file descriptor to run command \'%s\' does not exist.\n", 
	        argv[pos + 3]);
        fflush(stderr);
	    exitStatus = 1;
	    return;
    }
    else if (fDArray[atoi(argv[pos])] == -1 ||
             fDArray[atoi(argv[pos + 1])] == -1 ||
             fDArray[atoi(argv[pos + 2])] == -1)
    {
        fprintf(stderr, "Error encountered: file descriptor to run command \'%s\' does not exist.\n", 
	        argv[pos + 3]);
        fflush(stderr);
	    exitStatus = 1;
	    return;
    }
    if (PIDCount == PIDArraySize && resizePIDArray() == 0)
        return;
    PIDArray[PIDCount].out = malloc(32 * sizeof(*PIDArray->out));
    PIDArray[PIDCount].size = 32;
    PIDArray[PIDCount].length = 0;
    for (tempI = pos + 3; tempI != optind; tempI++)
    {
        if (PIDArray[PIDCount].length + (int) strlen(argv[tempI]) + 1 > PIDArray[PIDCount].size)
            resizePIDArrayOut(PIDCount);
        PIDArray[PIDCount].length += sprintf(PIDArray[PIDCount].out + PIDArray[PIDCount].length, "%s ", argv[tempI]);
    }
    // if (PIDArray[PIDCount].length + (int) strlen(argv[tempI]) + 1 > PIDArray[PIDCount].size)
    //         resizePIDArrayOut(PIDCount);
    // PIDArray[PIDCount].length += sprintf(PIDArray[PIDCount].out + PIDArray[PIDCount].length, "%s\n", argv[tempI]);
    if (verbose)    
    {
        for (tempI = pos - 1; tempI != optind - 1; tempI++)
        {
            fprintf(stdout, "%s ", argv[tempI]);
        }
        fprintf(stdout, "%s", argv[tempI]);
        fprintf(stdout, "\n");
        fflush(stdout);
    }
    // for (tempI = pos + 3; tempI != optind; tempI++)
    //     fprintf(stdout, "%s\n", argv[tempI]);
    p = fork();
    if (p == 0)
    {
        if (dup2(fDArray[atoi(argv[pos])], 0) < 0 ||
            dup2(fDArray[atoi(argv[pos + 1])], 1) < 0 ||
                dup2(fDArray[atoi(argv[pos + 2])], 2) < 0)
        {
            fprintf(stderr, "Error encountered duplicating file descriptors to run command \'%s\'.\n"
                    "Error code: %s.\n", argv[pos + 3], strerror(errno));
            exitStatus = 1;
            fflush(stderr);
            //return;
        }
        for (int i = 0; i != fDCount; i++)
            if (fDArray[i] > 2)
                close(fDArray[i]);
        char** temp = malloc((optind + 1) * sizeof(char**));
        for (int i = 0; i != optind; i++)
            temp[i] = argv[i];
        temp[optind] = NULL;
        execvp(temp[pos + 3], &temp[pos + 3]);
    }
    else if (p == -1)
    {
        fprintf(stderr, "Error forking to run command \'%s\'.\n"
            "Error code: %s. \n", argv[pos + 3], strerror(errno));
        fflush(stderr);
        exitStatus = 1;
        return;
    }
    else
    {
        PIDArray[PIDCount++].p = (id_t) p;
        return;
    }
    return;
}

void verboseOutput(char* option, char* arg)
{
    if (arg == NULL)
        fprintf(stdout, "%s\n", option);
    else
        fprintf(stdout, "%s %s\n", option, arg);
    fflush(stdout);
    return;
}

int resizeFDArray()
{
    fDArraySize *= 2;
    int *temp  = realloc(fDArray, fDArraySize * sizeof(*fDArray));
	if (temp == NULL)
	{
	    fprintf(stderr, "Error encountered resizing file descriptor list.\n"
		    "Error code: %s.\n", strerror(errno));
	    exitStatus = 1;
        fDArraySize /= 2;
        fflush(stderr);
	    return false;
	}
	else
    {
	    fDArray = temp;
        return true;
    }
}
void openFile(char* pathName, int flag)
{
    if (fDCount == fDArraySize && resizeFDArray() == 0)
        return;
    if (flagCheck)
    {
    	fDArray[fDCount] = open(pathName, flag | fileFlags, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
        flagCheck = false;
    }
    else
        fDArray[fDCount] = open(pathName, flag);
    if (fDArray[fDCount] < 0)
    {
        fprintf(stderr, "Error encountered opening file \'%s.\'\n"
            "Error code: %s.\n", pathName, strerror(errno));
        fflush(stderr);
        exitStatus = 1;
    }
    fDCount++;
    return;
}

void setFlags(int flag) 
{
    if (flagCheck)
	    fileFlags |= flag;
    else
    {
        fileFlags = flag;
        flagCheck = true;
    }
}

void doSegFault()
{
    char *shellWrecker = NULL;
    *shellWrecker = 'L';
    return;
}

void handlerFunc(int signum) 
{
    fprintf(stderr, "%d caught\n",
        signum);
    fflush(stderr);
    freeEverything();
    exit(signum);
}

void doSomeSignaling(void* optarg, struct sigaction* option)
{
    int signum = atoi(optarg);
    if (sigaction(signum, option, NULL) == -1)
    {
        fprintf(stderr, "Error encountered attempting to set up some sort of signal handling action.\n"
			"Error code: %s.\n", strerror(errno));
	    exitStatus = 1;
	    fflush(stderr);
    }
    else if (option->sa_handler == handlerFunc || SIG_IGN)
    {
        if (sigCount == sigIgnArraySize && resizeSIGArray() == false)
            return;
        sigIgnArray[sigCount++] = signum;
    }
    return;
}

void pipeItUp()
{
    if (fDCount + 2 > fDArraySize && resizeFDArray() == 0)
        return;
    int pipefd[2];
    if (pipe(pipefd) == -1)
    {
        fprintf(stderr, "Error opening pipe.\n"
            "Error code: %s.\n", strerror(errno));
        fflush(stderr);
        exitStatus = 1;
        fDCount += 2;
        return;
    }
    else
    {
        fDArray[fDCount] = pipefd[0];
        fDArray[++fDCount] = pipefd[1];
        fDCount++;
        return;
    }
}

void closeItUp(char* optarg)
{
    int fdNum = atoi(optarg);
    if (fdNum >= fDCount || fdNum < 0)
    {
        fprintf(stderr, "Error: Can't close file %d. Does not exist.\n", fdNum);
        fflush(stderr);
        exitStatus = 1;
        return;
    }
    else if (close(fDArray[fdNum]) == -1)
    {
        fprintf(stderr, "Error encountered closing file %d.\n"
            "Error code: %s.", fdNum, strerror(errno));
        fflush(stderr);
        exitStatus = 1;
        return;
    }
    else
    {
        fDArray[fdNum] = -1;
        return;
    }
}

void holdUp()
{
    for (int i = PIDStart; i != PIDCount; i++)
    {
        // if (waitpid( (pid_t) PIDArray[i].p, &status, 0) == -1)
        
        if (waitid(P_PID, PIDArray[i].p, &PIDArray[i].info, WEXITED) == -1)
        {
            fprintf(stderr, "Error: '--wait' unable to complete for child process %d.\n"
                "Error code: %s.\n", (int) PIDArray[i].p, strerror(errno));
            fflush(stderr);
            exitStatus = 1;
        }
        else if (PIDArray[i].info.si_code == CLD_EXITED)
        {
            fprintf(stdout, "exit %d %s\n", PIDArray[i].info.si_status, PIDArray[i].out);
            fflush(stdout);
        }
        else 
        {
            fprintf(stdout, "signal %d %s\n", PIDArray[i].info.si_status, PIDArray[i].out);
            fflush(stdout);
        }
    }
    PIDStart = PIDCount;    
}

int main(int argc, char **argv)
{
    static struct option long_options[] = {
        {"rdonly",    required_argument, NULL, 0}, 
        {"wronly",    required_argument, NULL, 1},
        {"command",   required_argument, NULL, 2},
        {"verbose",   no_argument,       NULL, 3},
        {"rdwr",      required_argument, NULL, 4},
    	{"append",    no_argument,       NULL, 5},
    	{"cloexec",   no_argument,       NULL, 6}, 
    	{"creat",     no_argument,       NULL, 7},
    	{"directory", no_argument,       NULL, 8}, 
    	{"dsync",     no_argument,       NULL, 9},
    	{"excl",      no_argument,       NULL, 10},
    	{"nofollow",  no_argument,       NULL, 11}, 
    	{"nonblock",  no_argument,       NULL, 12},
    	{"rsync",     no_argument,       NULL, 13},
    	{"sync",      no_argument,       NULL, 14},
    	{"trunc",     no_argument,       NULL, 15},
    	{"abort",     no_argument,       NULL, 16},
    	{"ignore",    required_argument, NULL, 17},
    	{"default",   required_argument, NULL, 18},
        {"catch",     required_argument, NULL, 19},
        {"pause",     no_argument,       NULL, 20},
        {"pipe",      no_argument,       NULL, 21},
        {"close",     required_argument, NULL, 22},
        {"wait",      no_argument,       NULL, 23},
        {"profile",   no_argument,       NULL, 24},
    	{0,           0,                 0,    0}
    };

    struct sigaction handle, ignore, dflt;
    handle.sa_handler = handlerFunc;
    ignore.sa_handler = SIG_IGN;
    dflt.sa_handler   = SIG_DFL;
    sigemptyset (&handle.sa_mask);
    sigemptyset (&ignore.sa_mask);
    sigemptyset (&dflt.sa_mask);
    handle.sa_flags = 0;
    ignore.sa_flags = 0;
    dflt.sa_flags   = 0;



    int opt;
    int currInd;
    bool verbose;
    int command;
    bool profile;
    struct rusage stats;
    struct timeval initialUserTime;
    struct timeval initialSysTime;
    struct timeval finalUserTime;
    struct timeval finalSysTime;


    profile = false;
    verbose = false;
    fDArray = malloc(25 * sizeof(*fDArray));
    fDCount = 0;
    fDArraySize = 25;
    PIDArray = malloc(10 * sizeof(*PIDArray));
    sigIgnArray = malloc(25 * sizeof(*sigIgnArray));
    sigIgnArraySize = 25;
    sigCount = 0;
    PIDArraySize = 10;
    PIDCount = 0;
    exitStatus = 0;
    opterr = 0;
    PIDStart = 0;
    flagCheck = 0;
    
    while (1)
    {
	   currInd = optind ? optind : 1;
        //fprintf(stdout, "%c\n", argv[optind][0]);
        opt = getopt_long(argc, argv, ":", long_options, NULL);

        if(profile)
        {
            getrusage(RUSAGE_SELF, &stats);
        }

        if (opt == -1)
            break;
        else if (verbose && opt != '?' && opt != ':' && opt != 2)
            verboseOutput(argv[currInd], optarg);

        switch(opt)
        {
            // bad option
            case '?' :
                fprintf(stderr, "Invalid Option: \'%s\'\n\n"
                    "Usage:\n"
                    "--rdonly *f*             (opens the file *f* for reading only)\n"
                    "--wronly *f*             (opens the file *f* for writing only)\n"
                    "--verbose                (outputs lines of each option to std output as they're executed\n"
                    "--command i o e cmd args (run command cmd with arguments args using i as stdin, o as stdout,"
                    " and e as stderr\n",
                    argv[currInd]);
                fflush(stderr);
                exitStatus = 1;
                break;    
            // missing argument
            case ':' :
                fprintf(stderr, "Invalid Usage: option \'%s\' requires argument(s)\n\n"
                    "Valid Usage:\n"           
                    "--rdonly *f*             (opens the file *f* for reading only)\n"
                    "--wronly *f*             (opens the file *f* for writing only)\n"
                    "--verbose                (outputs lines of each option to std output as they're executed\n"
                    "--command i o e cmd args (run command cmd with arguments args using i as stdin, o as stdout," 
                    " and e as stderr\n",
                    argv[currInd]);
                fflush(stderr);
                exitStatus = 1;
                break;
            // rdonly
            case 0 :
        	    // if (verbose)
        		//   verboseOutput(argv[currInd], optarg);
        	    openFile(optarg, O_RDONLY);
                break;        
    	    // wronly 
            case 1 :
        	    // if (verbose)
        		//   verboseOutput(argv[currInd], optarg);
                openFile(optarg, O_WRONLY);
                break;
    	    // command
        	case 2 :
        	{
        	    if ((optind + 3) > argc || (argv[optind + 2][0] == '-' && argv[optind + 2][1] == '-'))
        	    {
        	        fprintf(stderr, "Invalid usage: option '--command' requires at least 4 arguments.\n\n"
        		        "Valid usage: --command i o e cmd args (run command cmd with arguments args using i as stdin, o as stdout,"
                        " and e as stderr\n");
        		    fflush(stderr);
        		    exitStatus = 1;
        		    break;
          	    }
                for (int i = optind - 1; i != optind + 3; i++)
                {
                    if (argv[i][0] == '-' || argv[i][1] == '-')
                    {
                        fprintf(stderr, "Invalid usage: option '--command' requires at least 4 arguments.\n\n"
        		            "Valid usage: --command i o e cmd args (run command cmd with arguments args using i as stdin, o as stdout,"
                            " and e as stderr\n");
        		        fflush(stderr);
        		        exitStatus = 1;
                        optind = i;
        		        break;
                    }
                }
        	    command =  optind - 1;
                optind  += 3;
        	    while (optind != argc)
        	    {	 
        	        if ((argv[optind][0] != '-' || argv[optind][1] != '-'))
        	      	    optind++;
        		//else if (strlen(argv[optind] == 1))
        		//    optind++;
        		    else
        		        break;
        	    }
        	    doCommand(command, optind, verbose, argv);
        	    break;
            }
        	// verbose
        	case 3 :
        	    verbose = true;
                break;
        	// rdwr
        	case 4 :
        	    // if (verbose)
                //         verboseOutput(argv[currInd], optarg);
                openFile(optarg, O_RDWR);
                break;;
        	// append
        	case 5 :
        	    setFlags(O_APPEND);
                break;
        	// cloexec
        	case 6 :
        	    setFlags(O_CLOEXEC);
                break;
            // creat
        	case 7 :
        	    setFlags(O_CREAT);
                break;
            // directory
        	case 8 :
        	    setFlags(O_DIRECTORY);
                break;
            // dsync
        	case 9 :
        	    setFlags(O_DSYNC);
                break;
            // excl
        	case 10 :
        	    setFlags(O_EXCL);
                break;
            // nofollow
        	case 11 :
        	    setFlags(O_NOFOLLOW);
                break;
            // nonblock
        	case 12 :
        	    setFlags(O_NONBLOCK);
                break;
            // rsync
        	case 13 :
        	    setFlags(O_RSYNC);
                break;
            // sync
        	case 14 :
        	    setFlags(O_SYNC);
                break;
            // trunc   
        	case 15 :
        	    setFlags(O_TRUNC);
                break;
            // abort
        	case 16 :
        	    doSegFault();
                break;
            // ignore
            case 17 :
                doSomeSignaling(optarg, &ignore);
                break;
            // default
            case 18 :
                doSomeSignaling(optarg, &dflt);
                break;
            // catch
            case 19 :
                doSomeSignaling(optarg, &handle);
                break;
            // pause
            case 20 :
                pause();
                break;
            // pipe 
            case 21 :
                pipeItUp();
                break;
            // close
            case 22 :
                closeItUp(optarg);
                break;
            // wait
            case 23 :
                holdUp();
                break;
            // profile
            case 24 :
                profile = true;
                break;
        }

        if (profile && (opt != 24))
        {
            initialUserTime = stats.ru_utime;
            initialSysTime  = stats.ru_stime;
            getrusage(RUSAGE_SELF, &stats);
            timersub(&stats.ru_stime, &initialSysTime, &finalSysTime);
            timersub(&stats.ru_utime, &initialUserTime, &finalUserTime);
            fprintf(stdout, "Option: %s, System time: %lf ms, User Time: %lf ms\n",
                argv[currInd], finalSysTime.tv_usec + (finalSysTime.tv_sec * 1e6), finalUserTime.tv_usec + (finalUserTime.tv_sec * 1e6));
            if (opt == 23)
            {
                getrusage(RUSAGE_CHILDREN, &stats);
                fprintf(stdout, "children process(es) sum, System Time: %lf ms, User Time: %lf ms\n",
                    stats.ru_stime.tv_usec + (stats.ru_stime.tv_sec * 1e6), stats.ru_utime.tv_usec + (stats.ru_utime.tv_sec * 1e6));
            }
            fflush(stdout);
        }

    }

    int childStatus;
    childStatus = 0;
    bool signal;
    signal = false;
    for (int i = 0; i != PIDStart; i++)
    {
        if (!signal)
        {
            // fprintf(stdout, "%d\n", PIDArray[i].info.si_code);
            if (PIDArray[i].info.si_code == CLD_EXITED && (int) PIDArray[i].info.si_status > childStatus)
            {
                // fprintf(stdout, "1\n");
                childStatus = PIDArray[i].info.si_status;
            }
            else if (PIDArray[i].info.si_code != CLD_EXITED)
            {
                // fprintf(stdout, "2\n");
                signal = true;
                childStatus = PIDArray[i].info.si_status;
            }
        }
        else
        {
            signal = true;
                            // fprintf(stdout, "3\n");
            if (PIDArray[i].info.si_code == CLD_EXITED)
                continue;
            else if (PIDArray[i].info.si_status > childStatus)
                childStatus = PIDArray[i].info.si_status;
        }
        // fprintf(stdout, "%d\n", childStatus);
        // fflush(stdout);
    }
    if (signal)
    {
        for (int i = 0; i < sigCount; i++)
        {
            sigaction(sigIgnArray[i], &dflt, NULL);
        }
        freeEverything();
        raise(childStatus);
    }
    else if (childStatus)
    {
        freeEverything();
        return childStatus;
    }
    else
    {
        freeEverything();
        return exitStatus;
    }
}
