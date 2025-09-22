#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <linux/ioctl.h> 
#include <linux/types.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/serial.h>
#include <termios.h>
#include <stdbool.h>
#include <signal.h>
#include <sys/time.h>

#define BUF1K_READ (32*1024)

int main(int argc, char **argv)
{
    char *storedata = NULL;
    FILE *filewrite_fd = NULL;

    int filp, retval, len;
    fd_set	FdSet;
	struct timeval TimeOut;
    
    storedata = (char *)malloc(BUF1K_READ * sizeof(char));
    memset(storedata, 0, BUF1K_READ * sizeof(char));
    filp = open("/dev/Kconsole", O_RDWR | O_NOCTTY);
	if (filp < 0)
    {
		printf("open RSconsole failed!\n");
		return -1;
    }
    
    while(1)
    {
    	TimeOut.tv_sec = 1;
    	TimeOut.tv_usec = 0;
        FD_ZERO(&FdSet);
    	FD_SET(filp, &FdSet);

    	retval = select(filp + 1, &FdSet, NULL, NULL, &TimeOut);
    	switch(retval)
    	{
    		case -1:
    			break;
    		case 0:
    			//usleep(1000*50);
    			break;
    		default:
    			{
			if(FD_ISSET(filp, &FdSet))
    			{
    				len = read(filp, storedata, BUF1K_READ);
    				if (len != 0)
    				{
						printf("%s", storedata);
                        memset(storedata, 0, BUF1K_READ * sizeof(char));
    				}
                        else
                        {
                            continue;
                        }

    				}
    			}
    			break;
    	}
        //usleep(100);
    }

    close(filp);
    return 0;
}



