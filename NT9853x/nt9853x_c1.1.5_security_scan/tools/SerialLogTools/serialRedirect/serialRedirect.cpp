#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("miss argument\n");
        return 0;
    }

     
    char *tty_name = ttyname(STDOUT_FILENO);
    printf("tty_name: %s\n", tty_name);

    if (!strcmp(argv[1], "on"))
    {
         
        int tty = open(tty_name, O_RDONLY | O_WRONLY);
        ioctl(tty, TIOCCONS);
        perror("ioctl TIOCCONS");
        close(tty);
    }
    else if (!strcmp(argv[1], "off"))
    {
         
        int tty = open("/dev/console", O_RDONLY | O_WRONLY);
        ioctl(tty, TIOCCONS);
        perror("ioctl TIOCCONS");
        close(tty);
    }
    else
    {
        printf("error argument\n");
        return 0;
    }

    return 0;
}
